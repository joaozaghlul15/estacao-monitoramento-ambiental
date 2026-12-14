/****************************************************************************
 * stm32/src/stm32_i2c.c
 *
 *   Implementacao do driver do I2C1 (mestre, 100 kHz, polling). Cada espera
 *   por um flag tem prazo de STM32_I2C_TIMEOUT_MS; ao detectar NACK, erro de
 *   barramento ou estouro de prazo, a transacao e encerrada com STOP, os
 *   flags de erro sao limpos e o codigo de erro e devolvido.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stddef.h>

#include "stm32_i2c.h"
#include "stm32_gpio.h"
#include "stm32_rcc.h"
#include "stm32f411_memmap.h"
#include "stm32f411_i2c.h"
#include "armv7m.h"
#include "armv7m_systick.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define I2C1_REG(off)          (STM32_I2C1_BASE + (off))

/* Direcao no bit 0 do byte de endereco */

#define I2C_DIR_WRITE          0U
#define I2C_DIR_READ           1U

/* Recuperacao do barramento: 9 pulsos bastam para o escravo terminar o
 * byte que estava enviando e ver um NACK. */

#define I2C_RECOVER_PULSES     9
#define I2C_RECOVER_DELAY      200U  /* voltas do laco de espera de meio
                                      * periodo, folgado a 16 MHz */

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/* Prazo esgotado? A subtracao sem sinal continua certa quando o contador
 * de ticks da a volta. */

static int i2c_expired(uint32_t start)
{
  return (uint32_t)(armv7m_systick_gettick() - start) > STM32_I2C_TIMEOUT_MS;
}

/* Espera algum dos bits "flags" de SR1. Para antes se aparecer um erro. */

static int i2c_wait_sr1(uint32_t flags)
{
  uint32_t start = armv7m_systick_gettick();
  uint32_t sr1;

  for (;;)
    {
      sr1 = getreg32(I2C1_REG(STM32_I2C_SR1));

      if (sr1 & I2C_SR1_AF)
        {
          return STM32_I2C_ERR_NACK;
        }

      if (sr1 & (I2C_SR1_BERR | I2C_SR1_ARLO))
        {
          return STM32_I2C_ERR_BUS;
        }

      if (sr1 & flags)
        {
          return STM32_I2C_OK;
        }

      if (i2c_expired(start))
        {
          return STM32_I2C_ERR_TIMEOUT;
        }
    }
}

/* Espera o barramento ficar livre e o STOP anterior terminar. Se outro
 * dispositivo prende uma linha em nivel baixo, BUSY nunca cai: erro de
 * barramento, que o chamador resolve com stm32_i2c1_recover(). */

static int i2c_wait_idle(void)
{
  uint32_t start = armv7m_systick_gettick();

  while ((getreg32(I2C1_REG(STM32_I2C_SR2)) & I2C_SR2_BUSY) ||
         (getreg32(I2C1_REG(STM32_I2C_CR1)) & I2C_CR1_STOP))
    {
      if (i2c_expired(start))
        {
          return STM32_I2C_ERR_BUS;
        }
    }

  return STM32_I2C_OK;
}

/* Limpa ADDR: leitura de SR1 seguida de leitura de SR2 (RM0383). */

static void i2c_clear_addr(void)
{
  (void)getreg32(I2C1_REG(STM32_I2C_SR1));
  (void)getreg32(I2C1_REG(STM32_I2C_SR2));
}

/* Encerra a transacao depois de um erro e devolve o proprio erro. */

static int i2c_abort(int err)
{
  modifyreg32(I2C1_REG(STM32_I2C_CR1),
              I2C_CR1_ACK | I2C_CR1_POS,
              I2C_CR1_STOP);

  /* Os flags de erro de SR1 sao "rc_w0": limpam escrevendo 0. Escrever 1
   * nos demais bits nao tem efeito. */

  putreg32(~I2C_SR1_ERRORS & 0xFFFFU, I2C1_REG(STM32_I2C_SR1));

  return err;
}

/* Gera START (ou START repetido) e envia o endereco. Ao voltar com
 * sucesso, ADDR = 1 e SCL esta preso em nivel baixo ate o chamador limpar
 * ADDR: e a janela para ajustar ACK/POS antes de receber. */

static int i2c_start(uint8_t addr, uint8_t dir)
{
  int ret;

  modifyreg32(I2C1_REG(STM32_I2C_CR1), 0, I2C_CR1_START);

  ret = i2c_wait_sr1(I2C_SR1_SB);
  if (ret != STM32_I2C_OK)
    {
      return ret;
    }

  /* SB limpa com a leitura de SR1 (feita acima) seguida da escrita em DR */

  putreg32(((uint32_t)addr << 1) | dir, I2C1_REG(STM32_I2C_DR));

  return i2c_wait_sr1(I2C_SR1_ADDR);
}

/* Fase de escrita: envia len bytes e espera o ultimo sair (BTF). */

static int i2c_send(const uint8_t *buf, uint32_t len)
{
  uint32_t i;
  int ret;

  for (i = 0; i < len; i++)
    {
      ret = i2c_wait_sr1(I2C_SR1_TXE);
      if (ret != STM32_I2C_OK)
        {
          return ret;
        }

      putreg32(buf[i], I2C1_REG(STM32_I2C_DR));
    }

  if (len > 0)
    {
      return i2c_wait_sr1(I2C_SR1_BTF);
    }

  return STM32_I2C_OK;
}

static uint8_t i2c_read_dr(void)
{
  return (uint8_t)getreg32(I2C1_REG(STM32_I2C_DR));
}

/* Fase de leitura, logo depois de i2c_start(addr, I2C_DIR_READ). O NACK
 * do ultimo byte e o STOP precisam ser programados antes de ele chegar,
 * por isso ha um caminho para 1 byte, outro para 2 e outro para mais. */

static int i2c_receive(uint8_t *buf, uint32_t len)
{
  uint32_t i = 0;
  int ret;

  if (len == 1)
    {
      modifyreg32(I2C1_REG(STM32_I2C_CR1), I2C_CR1_ACK, 0);
      i2c_clear_addr();
      modifyreg32(I2C1_REG(STM32_I2C_CR1), 0, I2C_CR1_STOP);

      ret = i2c_wait_sr1(I2C_SR1_RXNE);
      if (ret != STM32_I2C_OK)
        {
          return ret;
        }

      buf[0] = i2c_read_dr();
      return STM32_I2C_OK;
    }

  if (len == 2)
    {
      /* POS = 1: o NACK vale para o segundo byte, nao para o primeiro */

      modifyreg32(I2C1_REG(STM32_I2C_CR1), I2C_CR1_ACK, I2C_CR1_POS);
      i2c_clear_addr();

      ret = i2c_wait_sr1(I2C_SR1_BTF);
      if (ret != STM32_I2C_OK)
        {
          return ret;
        }

      modifyreg32(I2C1_REG(STM32_I2C_CR1), I2C_CR1_POS, I2C_CR1_STOP);
      buf[0] = i2c_read_dr();
      buf[1] = i2c_read_dr();
      return STM32_I2C_OK;
    }

  /* Mais de 2 bytes: ACK em todos ate faltarem 3 */

  modifyreg32(I2C1_REG(STM32_I2C_CR1), 0, I2C_CR1_ACK);
  i2c_clear_addr();

  while (len - i > 3)
    {
      ret = i2c_wait_sr1(I2C_SR1_RXNE);
      if (ret != STM32_I2C_OK)
        {
          return ret;
        }

      buf[i++] = i2c_read_dr();
    }

  /* BTF: byte N-2 em DR e N-1 no registrador de deslocamento */

  ret = i2c_wait_sr1(I2C_SR1_BTF);
  if (ret != STM32_I2C_OK)
    {
      return ret;
    }

  modifyreg32(I2C1_REG(STM32_I2C_CR1), I2C_CR1_ACK, 0);
  buf[i++] = i2c_read_dr();

  /* BTF: byte N-1 em DR e N no registrador de deslocamento (ja com NACK) */

  ret = i2c_wait_sr1(I2C_SR1_BTF);
  if (ret != STM32_I2C_OK)
    {
      return ret;
    }

  modifyreg32(I2C1_REG(STM32_I2C_CR1), 0, I2C_CR1_STOP);
  buf[i++] = i2c_read_dr();

  ret = i2c_wait_sr1(I2C_SR1_RXNE);
  if (ret != STM32_I2C_OK)
    {
      return ret;
    }

  buf[i] = i2c_read_dr();
  return STM32_I2C_OK;
}

/* Espera de meio periodo do SCL na recuperacao (antes do I2C funcionar,
 * entao sem depender de tick). */

static void i2c_recover_delay(void)
{
  volatile uint32_t n;

  for (n = 0; n < I2C_RECOVER_DELAY; n++)
    {
    }
}

/* Linha em nivel baixo: zera o ODR e so depois vira saida, para nunca
 * dirigir nivel alto. */

static void i2c_line_low(uint8_t port, uint8_t pin)
{
  stm32_gpio_write(port, pin, 0);
  stm32_gpio_config(port, pin, STM32_GPIO_OUTPUT, STM32_GPIO_NOPULL);
}

/* Linha solta: entrada com pull-up, o nivel alto vem dos resistores. */

static void i2c_line_release(uint8_t port, uint8_t pin)
{
  stm32_gpio_config(port, pin, STM32_GPIO_INPUT, STM32_GPIO_PULLUP);
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int stm32_i2c1_init(uint32_t pclk1_hz)
{
  uint32_t freq_mhz = pclk1_hz / 1000000U;
  uint32_t ccr;

  if (freq_mhz < 2 || freq_mhz > 50)
    {
      return STM32_I2C_ERR_PARAM;
    }

  ccr = pclk1_hz / (2U * STM32_I2C_SPEED_HZ);
  if (ccr < 4)
    {
      ccr = 4;  /* minimo permitido no modo padrao */
    }

  stm32_rcc_enable_i2c1();
  stm32_rcc_reset_i2c1();

  /* Com PE = 0 os registradores de tempo podem ser escritos */

  putreg32(0, I2C1_REG(STM32_I2C_CR1));
  putreg32(freq_mhz << I2C_CR2_FREQ_SHIFT, I2C1_REG(STM32_I2C_CR2));
  putreg32(ccr & I2C_CCR_CCR_MASK, I2C1_REG(STM32_I2C_CCR));
  putreg32((freq_mhz + 1U) & I2C_TRISE_MASK, I2C1_REG(STM32_I2C_TRISE));
  putreg32(I2C_OAR1_BIT14, I2C1_REG(STM32_I2C_OAR1));

  putreg32(I2C_CR1_PE, I2C1_REG(STM32_I2C_CR1));

  return STM32_I2C_OK;
}

int stm32_i2c1_write(uint8_t addr, const uint8_t *buf, uint32_t len)
{
  int ret;

  if (addr > 0x7F || (len > 0 && buf == NULL))
    {
      return STM32_I2C_ERR_PARAM;
    }

  ret = i2c_wait_idle();
  if (ret != STM32_I2C_OK)
    {
      return ret;
    }

  ret = i2c_start(addr, I2C_DIR_WRITE);
  if (ret != STM32_I2C_OK)
    {
      return i2c_abort(ret);
    }

  i2c_clear_addr();

  ret = i2c_send(buf, len);
  if (ret != STM32_I2C_OK)
    {
      return i2c_abort(ret);
    }

  modifyreg32(I2C1_REG(STM32_I2C_CR1), 0, I2C_CR1_STOP);
  return STM32_I2C_OK;
}

int stm32_i2c1_write_read(uint8_t addr, uint8_t reg,
                          uint8_t *buf, uint32_t len)
{
  int ret;

  if (addr > 0x7F || buf == NULL || len == 0)
    {
      return STM32_I2C_ERR_PARAM;
    }

  ret = i2c_wait_idle();
  if (ret != STM32_I2C_OK)
    {
      return ret;
    }

  /* Fase 1: escreve o numero do registrador */

  ret = i2c_start(addr, I2C_DIR_WRITE);
  if (ret != STM32_I2C_OK)
    {
      return i2c_abort(ret);
    }

  i2c_clear_addr();

  ret = i2c_send(&reg, 1);
  if (ret != STM32_I2C_OK)
    {
      return i2c_abort(ret);
    }

  /* Fase 2: START repetido e leitura */

  ret = i2c_start(addr, I2C_DIR_READ);
  if (ret != STM32_I2C_OK)
    {
      return i2c_abort(ret);
    }

  ret = i2c_receive(buf, len);
  if (ret != STM32_I2C_OK)
    {
      return i2c_abort(ret);
    }

  return STM32_I2C_OK;
}

int stm32_i2c1_read(uint8_t addr, uint8_t *buf, uint32_t len)
{
  int ret;

  if (addr > 0x7F || buf == NULL || len == 0)
    {
      return STM32_I2C_ERR_PARAM;
    }

  ret = i2c_wait_idle();
  if (ret != STM32_I2C_OK)
    {
      return ret;
    }

  ret = i2c_start(addr, I2C_DIR_READ);
  if (ret != STM32_I2C_OK)
    {
      return i2c_abort(ret);
    }

  ret = i2c_receive(buf, len);
  if (ret != STM32_I2C_OK)
    {
      return i2c_abort(ret);
    }

  return STM32_I2C_OK;
}

int stm32_i2c1_recover(uint8_t scl_port, uint8_t scl_pin,
                       uint8_t sda_port, uint8_t sda_pin)
{
  int i;

  /* Habilita o clock antes de acessar os registradores do I2C1. */

  stm32_rcc_enable_i2c1();

  /* Desliga o periferico para assumir os pinos como GPIO */

  modifyreg32(I2C1_REG(STM32_I2C_CR1), I2C_CR1_PE, 0);

  i2c_line_release(scl_port, scl_pin);
  i2c_line_release(sda_port, sda_pin);
  i2c_recover_delay();

  /* Pulsos de clock enquanto o escravo segura SDA */

  for (i = 0; i < I2C_RECOVER_PULSES &&
              stm32_gpio_read(sda_port, sda_pin) == 0; i++)
    {
      i2c_line_low(scl_port, scl_pin);
      i2c_recover_delay();
      i2c_line_release(scl_port, scl_pin);
      i2c_recover_delay();
    }

  /* Condicao de STOP: SDA sobe com SCL em nivel alto */

  i2c_line_low(sda_port, sda_pin);
  i2c_recover_delay();
  i2c_line_release(sda_port, sda_pin);
  i2c_recover_delay();

  if (stm32_gpio_read(scl_port, scl_pin) == 0 ||
      stm32_gpio_read(sda_port, sda_pin) == 0)
    {
      return STM32_I2C_ERR_BUS;
    }

  return STM32_I2C_OK;
}
