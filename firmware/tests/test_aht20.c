/****************************************************************************
 * tests/test_aht20.c
 *
 *   Testes do driver do AHT20 sobre o barramento I2C falso: init em 0x38,
 *   sensor ausente, leitura com T=25C e H=50%, sample NULL, read antes do
 *   init.
 *
 ****************************************************************************/

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "aht20.h"
#include "mock_i2c_bus.h"

/* Stub para millis/delay no PC: o tick avanca 1 ms a cada chamada. */

static uint32_t g_fake_ticks;

uint32_t armv7m_systick_gettick(void)
{
  return g_fake_ticks++;
}

/* Dados de um AHT20 calibrado com T=25C e H=50%:
 *   status = 0x08 (calibrado, nao busy)
 *   umidade_raw = 0x80000 (50%)
 *   temperatura_raw = 0x60000 (25C)
 */

static const uint8_t g_data[6] =
{
  0x08,
  0x80, 0x00, 0x06, 0x00, 0x00
};

static void add_sensor(void)
{
  assert(mock_i2c_bus_add_device(AHT20_I2C_ADDR) == 0);
  mock_i2c_bus_set_regs(AHT20_I2C_ADDR, 0x00, g_data, 6);
}

static void test_init_ok(void)
{
  mock_i2c_bus_reset();
  add_sensor();

  assert(aht20_init() == AHT20_OK);
  printf("test_init_ok: OK\n");
}

static void test_init_not_found(void)
{
  mock_i2c_bus_reset();
  assert(aht20_init() == AHT20_ERR_NOT_FOUND);
  printf("test_init_not_found: OK\n");
}

static void test_read_t_h(void)
{
  struct aht20_sample s;

  mock_i2c_bus_reset();
  add_sensor();
  assert(aht20_init() == AHT20_OK);

  memset(&s, 0, sizeof(s));
  assert(aht20_read(&s) == AHT20_OK);

  printf("  T = %ld (x0,01 C), H = %lu (x0,01 %%)\n",
         (long)s.temp_c_x100, (unsigned long)s.hum_x100);

  assert(s.temp_c_x100 == 2500);
  assert(s.hum_x100 == 5000);

  printf("test_read_t_h: OK\n");
}

static void test_read_null(void)
{
  mock_i2c_bus_reset();
  add_sensor();
  assert(aht20_init() == AHT20_OK);

  assert(aht20_read(NULL) == AHT20_ERR_PARAM);
  printf("test_read_null: OK\n");
}

static void test_read_before_init(void)
{
  struct aht20_sample s;

  mock_i2c_bus_reset();
  add_sensor();

  memset(&s, 0, sizeof(s));
  assert(aht20_read(&s) == AHT20_ERR_NOT_INIT);
  printf("test_read_before_init: OK\n");
}

int main(void)
{
  /* Ordem: test_read_before_init precisa rodar antes de qualquer init. */

  test_read_before_init();
  test_init_not_found();
  test_init_ok();
  test_read_t_h();
  test_read_null();

  printf("Todos os testes do AHT20 passaram!\n");
  return 0;
}
