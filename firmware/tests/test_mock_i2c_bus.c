/****************************************************************************
 * tests/test_mock_i2c_bus.c
 *
 *   Confere o proprio barramento falso antes de os testes do BME280 e do
 *   SSD1306 dependerem dele: NACK em endereco ausente, leitura dos bytes
 *   programados, escrita de registrador, log de escrita e erro forcado.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "mock_i2c_bus.h"

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static void test_absent_device_nacks(void)
{
  uint8_t id = 0xAA;

  mock_i2c_bus_reset();

  assert(i2c_bus_init() == I2C_BUS_OK);
  assert(i2c_bus_write(0x3C, NULL, 0) == I2C_BUS_ERR_NACK);
  assert(i2c_bus_read_reg(0x76, 0xD0, &id, 1) == I2C_BUS_ERR_NACK);
  assert(id == 0xAA);
  assert(mock_i2c_bus_last_addr() == 0x76);

  printf("test_absent_device_nacks: OK\n");
}

static void test_read_programmed_regs(void)
{
  const uint8_t chip_id = 0x60;
  const uint8_t calib[3] = {0x70, 0x6B, 0x43};
  uint8_t buf[3] = {0};

  mock_i2c_bus_reset();
  assert(mock_i2c_bus_add_device(0x76) == 0);
  mock_i2c_bus_set_regs(0x76, 0xD0, &chip_id, 1);
  mock_i2c_bus_set_regs(0x76, 0x88, calib, 3);

  assert(i2c_bus_read_reg(0x76, 0xD0, buf, 1) == I2C_BUS_OK);
  assert(buf[0] == 0x60);

  assert(i2c_bus_read_reg(0x76, 0x88, buf, 3) == I2C_BUS_OK);
  assert(buf[0] == 0x70 && buf[1] == 0x6B && buf[2] == 0x43);
  assert(mock_i2c_bus_read_count() == 2);

  printf("test_read_programmed_regs: OK\n");
}

static void test_write_updates_regs_and_log(void)
{
  const uint8_t ctrl[3] = {0xF4, 0x27, 0xA0};  /* F4 = 27, F5 = A0 */
  const uint8_t cmd[2] = {0x00, 0xAF};
  const uint8_t *log;

  mock_i2c_bus_reset();
  assert(mock_i2c_bus_add_device(0x76) == 0);
  assert(mock_i2c_bus_add_device(0x3C) == 0);

  assert(i2c_bus_write(0x76, ctrl, 3) == I2C_BUS_OK);
  assert(mock_i2c_bus_get_reg(0x76, 0xF4) == 0x27);
  assert(mock_i2c_bus_get_reg(0x76, 0xF5) == 0xA0);

  assert(i2c_bus_write(0x3C, cmd, 2) == I2C_BUS_OK);
  assert(mock_i2c_bus_write_count() == 2);

  log = mock_i2c_bus_log();
  assert(mock_i2c_bus_log_len() == 5);
  assert(log[0] == 0xF4 && log[2] == 0xA0 && log[3] == 0x00 &&
         log[4] == 0xAF);

  mock_i2c_bus_log_clear();
  assert(mock_i2c_bus_log_len() == 0);

  printf("test_write_updates_regs_and_log: OK\n");
}

static void test_fail_next(void)
{
  uint8_t id;

  mock_i2c_bus_reset();
  assert(mock_i2c_bus_add_device(0x76) == 0);

  mock_i2c_bus_fail_next(I2C_BUS_ERR_TIMEOUT);
  assert(i2c_bus_read_reg(0x76, 0xD0, &id, 1) == I2C_BUS_ERR_TIMEOUT);

  /* O erro vale so para uma transacao */

  assert(i2c_bus_read_reg(0x76, 0xD0, &id, 1) == I2C_BUS_OK);

  printf("test_fail_next: OK\n");
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int main(void)
{
  test_absent_device_nacks();
  test_read_programmed_regs();
  test_write_updates_regs_and_log();
  test_fail_next();

  printf("Todos os testes do barramento falso passaram!\n");

  return 0;
}
