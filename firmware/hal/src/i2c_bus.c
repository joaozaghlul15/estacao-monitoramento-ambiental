/****************************************************************************
 * hal/src/i2c_bus.c
 *
 *   Implementacao do barramento I2C da HAL sobre o I2C1 do STM32. E aqui
 *   que a placa (board.h: pinos PB6/PB7, AF4, clock da APB1) encontra o
 *   driver do chip (stm32_i2c), que nao conhece a placa.
 *
 *   Se uma transacao termina com o barramento travado (erro de barramento
 *   ou prazo esgotado), o barramento e destravado e reconfigurado antes de
 *   devolver o erro, para que a proxima tentativa tenha chance de dar
 *   certo. NACK nao exige isso: e so um dispositivo que nao respondeu.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "i2c_bus.h"
#include "board.h"
#include "stm32_gpio.h"
#include "stm32_i2c.h"

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/* Traduz o codigo do driver do chip para o codigo da HAL, para os drivers
 * de dispositivo nao dependerem do stm32_i2c.h. */

static int i2c_bus_errcode(int ret)
{
  switch (ret)
    {
      case STM32_I2C_OK:
        return I2C_BUS_OK;

      case STM32_I2C_ERR_NACK:
        return I2C_BUS_ERR_NACK;

      case STM32_I2C_ERR_TIMEOUT:
        return I2C_BUS_ERR_TIMEOUT;

      case STM32_I2C_ERR_PARAM:
        return I2C_BUS_ERR_PARAM;

      default:
        return I2C_BUS_ERR_BUS;
    }
}

/* Depois de um erro grave: destrava as linhas e reconfigura o I2C1. O erro
 * original e o que vai para o chamador. */

static int i2c_bus_handle_error(int ret)
{
  if (ret == STM32_I2C_ERR_TIMEOUT || ret == STM32_I2C_ERR_BUS)
    {
      (void)i2c_bus_init();
    }

  return i2c_bus_errcode(ret);
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int i2c_bus_init(void)
{
  int ret;

  /* O recover devolve erro se alguma linha continuar em nivel baixo, mas
   * mesmo assim o periferico e configurado: o erro e informado no fim. */

  ret = stm32_i2c1_recover(BOARD_I2C1_SCL_PORT, BOARD_I2C1_SCL_PIN,
                           BOARD_I2C1_SDA_PORT, BOARD_I2C1_SDA_PIN);

  stm32_gpio_config_af(BOARD_I2C1_SCL_PORT, BOARD_I2C1_SCL_PIN,
                       BOARD_I2C1_AF, STM32_GPIO_OPENDRAIN,
                       STM32_GPIO_PULLUP);
  stm32_gpio_config_af(BOARD_I2C1_SDA_PORT, BOARD_I2C1_SDA_PIN,
                       BOARD_I2C1_AF, STM32_GPIO_OPENDRAIN,
                       STM32_GPIO_PULLUP);

  if (stm32_i2c1_init(BOARD_PCLK1_HZ) != STM32_I2C_OK)
    {
      return I2C_BUS_ERR_PARAM;
    }

  return i2c_bus_errcode(ret);
}

int i2c_bus_write(uint8_t addr, const uint8_t *buf, uint32_t len)
{
  return i2c_bus_handle_error(stm32_i2c1_write(addr, buf, len));
}

int i2c_bus_read_reg(uint8_t addr, uint8_t reg, uint8_t *buf, uint32_t len)
{
  return i2c_bus_handle_error(stm32_i2c1_write_read(addr, reg, buf, len));
}

int i2c_bus_read(uint8_t addr, uint8_t *buf, uint32_t len)
{
  return i2c_bus_handle_error(stm32_i2c1_read(addr, buf, len));
}
