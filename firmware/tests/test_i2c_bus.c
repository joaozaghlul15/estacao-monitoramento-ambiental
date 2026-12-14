/****************************************************************************
 * tests/test_i2c_bus.c
 *
 *   Testes do hal/src/i2c_bus.c no PC. O driver do chip (stm32_i2c e
 *   stm32_gpio) e trocado por funcoes falsas que registram as chamadas,
 *   para conferir que o i2c_bus:
 *     - configura PB6/PB7 em AF4, open-drain, pull-up e passa o PCLK1;
 *     - destrava o barramento antes de configurar o periferico;
 *     - repassa os argumentos e traduz os codigos de erro;
 *     - destrava e reconfigura o barramento depois de timeout ou erro de
 *       barramento, mas nao depois de um simples NACK.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "board.h"
#include "i2c_bus.h"
#include "stm32_gpio.h"
#include "stm32_i2c.h"

/****************************************************************************
 * Private Data
 ****************************************************************************/

/* Registro das chamadas: cada letra e uma chamada, na ordem.
 *   R = recover, A = config_af, I = init, W = write, X = write_read */

static char g_calls[64];
static int g_ncalls;

static int g_af_count;
static uint8_t g_af_port[4];
static uint8_t g_af_pin[4];
static uint8_t g_af_af[4];
static uint8_t g_af_otype[4];
static uint8_t g_af_pull[4];

static uint32_t g_init_pclk1;
static uint8_t g_recover_pins[4];

static uint8_t g_last_addr;
static uint8_t g_last_reg;
static const uint8_t *g_last_buf;
static uint32_t g_last_len;

static int g_ret_recover;
static int g_ret_transfer;

/****************************************************************************
 * Mock Functions
 ****************************************************************************/

static void record(char c)
{
  assert(g_ncalls < (int)sizeof(g_calls) - 1);
  g_calls[g_ncalls++] = c;
  g_calls[g_ncalls] = '\0';
}

void stm32_gpio_config_af(uint8_t port, uint8_t pin, uint8_t af,
                          uint8_t otype, uint8_t pull)
{
  record('A');
  assert(g_af_count < 4);
  g_af_port[g_af_count]  = port;
  g_af_pin[g_af_count]   = pin;
  g_af_af[g_af_count]    = af;
  g_af_otype[g_af_count] = otype;
  g_af_pull[g_af_count]  = pull;
  g_af_count++;
}

int stm32_i2c1_init(uint32_t pclk1_hz)
{
  record('I');
  g_init_pclk1 = pclk1_hz;
  return STM32_I2C_OK;
}

int stm32_i2c1_recover(uint8_t scl_port, uint8_t scl_pin,
                       uint8_t sda_port, uint8_t sda_pin)
{
  record('R');
  g_recover_pins[0] = scl_port;
  g_recover_pins[1] = scl_pin;
  g_recover_pins[2] = sda_port;
  g_recover_pins[3] = sda_pin;
  return g_ret_recover;
}

int stm32_i2c1_write(uint8_t addr, const uint8_t *buf, uint32_t len)
{
  record('W');
  g_last_addr = addr;
  g_last_buf = buf;
  g_last_len = len;
  return g_ret_transfer;
}

int stm32_i2c1_write_read(uint8_t addr, uint8_t reg,
                          uint8_t *buf, uint32_t len)
{
  record('X');
  g_last_addr = addr;
  g_last_reg = reg;
  g_last_buf = buf;
  g_last_len = len;
  return g_ret_transfer;
}

int stm32_i2c1_read(uint8_t addr, uint8_t *buf, uint32_t len)
{
  record('P');
  g_last_addr = addr;
  g_last_buf = buf;
  g_last_len = len;
  return g_ret_transfer;
}

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static void reset_test(void)
{
  g_ncalls = 0;
  g_calls[0] = '\0';
  g_af_count = 0;
  g_init_pclk1 = 0;
  g_ret_recover = STM32_I2C_OK;
  g_ret_transfer = STM32_I2C_OK;
}

static void test_init(void)
{
  int i;

  reset_test();

  assert(i2c_bus_init() == I2C_BUS_OK);

  /* Destrava primeiro, depois pinos, depois o periferico */

  assert(g_calls[0] == 'R' && g_calls[1] == 'A' &&
         g_calls[2] == 'A' && g_calls[3] == 'I' && g_calls[4] == '\0');

  assert(g_recover_pins[0] == BOARD_I2C1_SCL_PORT);
  assert(g_recover_pins[1] == BOARD_I2C1_SCL_PIN);
  assert(g_recover_pins[2] == BOARD_I2C1_SDA_PORT);
  assert(g_recover_pins[3] == BOARD_I2C1_SDA_PIN);

  /* PB6 e PB7, AF4, open-drain, pull-up */

  assert(g_af_port[0] == 1 && g_af_pin[0] == 6);
  assert(g_af_port[1] == 1 && g_af_pin[1] == 7);

  for (i = 0; i < 2; i++)
    {
      assert(g_af_af[i] == 4);
      assert(g_af_otype[i] == STM32_GPIO_OPENDRAIN);
      assert(g_af_pull[i] == STM32_GPIO_PULLUP);
    }

  assert(g_init_pclk1 == BOARD_PCLK1_HZ);
  assert(g_init_pclk1 == 16000000U);

  printf("test_init: OK\n");
}

static void test_init_bus_stuck(void)
{
  reset_test();
  g_ret_recover = STM32_I2C_ERR_BUS;

  /* Mesmo com a linha presa, o periferico e configurado e o erro volta */

  assert(i2c_bus_init() == I2C_BUS_ERR_BUS);
  assert(g_calls[3] == 'I');

  printf("test_init_bus_stuck: OK\n");
}

static void test_write_passes_arguments(void)
{
  const uint8_t data[3] = {0x00, 0xAE, 0xA8};

  reset_test();

  assert(i2c_bus_write(BOARD_I2C_ADDR_SSD1306, data, 3) == I2C_BUS_OK);
  assert(g_calls[0] == 'W' && g_calls[1] == '\0');
  assert(g_last_addr == 0x3C);
  assert(g_last_buf == data);
  assert(g_last_len == 3);

  printf("test_write_passes_arguments: OK\n");
}

static void test_read_reg_passes_arguments(void)
{
  uint8_t id;

  reset_test();

  assert(i2c_bus_read_reg(BOARD_I2C_ADDR_BME280, 0xD0, &id, 1) ==
         I2C_BUS_OK);
  assert(g_calls[0] == 'X' && g_calls[1] == '\0');
  assert(g_last_addr == 0x76);
  assert(g_last_reg == 0xD0);
  assert(g_last_buf == &id);
  assert(g_last_len == 1);

  printf("test_read_reg_passes_arguments: OK\n");
}

static void test_nack_does_not_reinit(void)
{
  uint8_t id;

  reset_test();
  g_ret_transfer = STM32_I2C_ERR_NACK;

  assert(i2c_bus_write(0x3C, NULL, 0) == I2C_BUS_ERR_NACK);
  assert(i2c_bus_read_reg(0x77, 0xD0, &id, 1) == I2C_BUS_ERR_NACK);

  /* Nenhum recover/init: so as duas transacoes */

  assert(g_calls[0] == 'W' && g_calls[1] == 'X' && g_calls[2] == '\0');

  printf("test_nack_does_not_reinit: OK\n");
}

static void test_timeout_recovers(void)
{
  uint8_t buf[2];

  reset_test();
  g_ret_transfer = STM32_I2C_ERR_TIMEOUT;

  assert(i2c_bus_read_reg(0x76, 0xF7, buf, 2) == I2C_BUS_ERR_TIMEOUT);
  assert(g_calls[0] == 'X' && g_calls[1] == 'R' && g_calls[2] == 'A' &&
         g_calls[3] == 'A' && g_calls[4] == 'I' && g_calls[5] == '\0');

  printf("test_timeout_recovers: OK\n");
}

static void test_bus_error_recovers(void)
{
  const uint8_t data[2] = {0xF4, 0x27};

  reset_test();
  g_ret_transfer = STM32_I2C_ERR_BUS;

  /* O erro devolvido e o da transacao, nao o do init que vem depois */

  assert(i2c_bus_write(0x76, data, 2) == I2C_BUS_ERR_BUS);
  assert(g_calls[0] == 'W' && g_calls[1] == 'R' && g_calls[4] == 'I');

  printf("test_bus_error_recovers: OK\n");
}

static void test_param_error(void)
{
  reset_test();
  g_ret_transfer = STM32_I2C_ERR_PARAM;

  assert(i2c_bus_write(0x80, NULL, 0) == I2C_BUS_ERR_PARAM);
  assert(g_calls[0] == 'W' && g_calls[1] == '\0');

  printf("test_param_error: OK\n");
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int main(void)
{
  test_init();
  test_init_bus_stuck();
  test_write_passes_arguments();
  test_read_reg_passes_arguments();
  test_nack_does_not_reinit();
  test_timeout_recovers();
  test_bus_error_recovers();
  test_param_error();

  printf("Todos os testes do i2c_bus passaram!\n");

  return 0;
}
