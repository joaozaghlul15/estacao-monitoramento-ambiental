/****************************************************************************
 * tests/test_bmp280.c
 *
 *   Testes do driver do BMP280 sobre o barramento I2C falso: procura do
 *   sensor em 0x76/0x77 (inclusive com ID errado no primeiro endereco),
 *   chip ID, configuracao escrita, montagem dos valores brutos e
 *   compensacao. Sem umidade (o BMP280 nao tem sensor de umidade).
 *
 *   Calibracao de temperatura e pressao e valores brutos: exemplo oficial
 *   da Bosch (datasheet do BMP280, BST-BMP280-DS001, secao 3.12):
 *     dig_T1..T3 = 27504, 26435, -1000            adc_T = 519888
 *     dig_P1..P9 = 36477, -10685, 3024, 2855, 140, -7, 15500, -14600, 6000
 *     adc_P = 415148
 *     Resultado do datasheet: T = 25,08 C (t_fine = 128422) e
 *     p = 100653,27 Pa (versao de 64 bits). A versao de 32 bits que usamos
 *     da 100656 Pa, 3 Pa acima: dentro da resolucao dela.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "bmp280.h"
#include "board.h"
#include "mock_i2c_bus.h"

/****************************************************************************
 * Private Data
 ****************************************************************************/

/* 0x88..0x9F: dig_T1..dig_P9 em little-endian */

static const uint8_t g_calib_tp[24] =
{
  0x70, 0x6B,   /* dig_T1 = 27504  */
  0x43, 0x67,   /* dig_T2 = 26435  */
  0x18, 0xFC,   /* dig_T3 = -1000  */
  0x7D, 0x8E,   /* dig_P1 = 36477  */
  0x43, 0xD6,   /* dig_P2 = -10685 */
  0xD0, 0x0B,   /* dig_P3 = 3024   */
  0x27, 0x0B,   /* dig_P4 = 2855   */
  0x8C, 0x00,   /* dig_P5 = 140    */
  0xF9, 0xFF,   /* dig_P6 = -7     */
  0x8C, 0x3C,   /* dig_P7 = 15500  */
  0xF8, 0xC6,   /* dig_P8 = -14600 */
  0x70, 0x17    /* dig_P9 = 6000   */
};

/* 0xF7..0xFC: adc_P = 415148 = 0x655AC, adc_T = 519888 = 0x7EED0.
 * Os 4 bits baixos de xlsb nao sao usados e ficam com lixo de proposito. */

static const uint8_t g_data[6] =
{
  0x65, 0x5A, 0xC7,
  0x7E, 0xED, 0x0F
};

/* Dados no valor de reset: medicao ainda nao feita */

static const uint8_t g_data_reset[6] =
{
  0x80, 0x00, 0x00,
  0x80, 0x00, 0x00
};

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/* Coloca no barramento falso um BMP280 calibrado com os dados acima. */

static void add_sensor(uint8_t addr, uint8_t chip_id)
{
  assert(mock_i2c_bus_add_device(addr) == 0);
  mock_i2c_bus_set_regs(addr, 0xD0, &chip_id, 1);
  mock_i2c_bus_set_regs(addr, 0x88, g_calib_tp, sizeof(g_calib_tp));
  mock_i2c_bus_set_regs(addr, 0xF7, g_data, sizeof(g_data));
}

static void test_init_at_0x76(void)
{
  const uint8_t *log;

  mock_i2c_bus_reset();
  add_sensor(0x76, BMP280_CHIP_ID);

  assert(bmp280_init() == BMP280_OK);
  assert(mock_i2c_bus_last_addr() == 0x76);

  /* config = 1000 ms, sem filtro; ctrl_meas = T x1, P x1, modo normal.
   * Sem ctrl_hum (o BMP280 nao tem). */

  assert(mock_i2c_bus_get_reg(0x76, 0xF5) == 0xA0);
  assert(mock_i2c_bus_get_reg(0x76, 0xF4) == 0x27);

  /* Ordem: config (0xF5) antes de ctrl_meas (0xF4) */

  log = mock_i2c_bus_log();
  assert(mock_i2c_bus_log_len() == 4);
  assert(log[0] == 0xF5 && log[2] == 0xF4);

  printf("test_init_at_0x76: OK\n");
}

static void test_init_at_0x77(void)
{
  struct bmp280_sample s;

  mock_i2c_bus_reset();
  add_sensor(0x77, BMP280_CHIP_ID);

  assert(bmp280_init() == BMP280_OK);
  assert(mock_i2c_bus_get_reg(0x77, 0xF4) == 0x27);

  assert(bmp280_read(&s) == BMP280_OK);
  assert(mock_i2c_bus_last_addr() == 0x77);

  printf("test_init_at_0x77: OK\n");
}

static void test_init_errors(void)
{
  struct bmp280_sample s;

  /* Ninguem no barramento */

  mock_i2c_bus_reset();
  assert(bmp280_init() == BMP280_ERR_NOT_FOUND);
  assert(bmp280_read(&s) == BMP280_ERR_NOT_INIT);

  /* ID errado em 0x76 e nada em 0x77: devolve CHIP_ID depois de tentar
   * os dois enderecos (sao 2 leituras). */

  mock_i2c_bus_reset();
  add_sensor(0x76, 0x60);   /* BME280 no lugar do BMP280 */
  assert(bmp280_init() == BMP280_ERR_CHIP_ID);
  assert(mock_i2c_bus_write_count() == 0);
  assert(mock_i2c_bus_read_count() == 2);
  assert(bmp280_read(&s) == BMP280_ERR_NOT_INIT);

  /* ID errado em 0x76 mas BMP280 valido em 0x77: acha no segundo. */

  mock_i2c_bus_reset();
  add_sensor(0x76, 0x60);
  add_sensor(0x77, BMP280_CHIP_ID);
  assert(bmp280_init() == BMP280_OK);
  assert(mock_i2c_bus_last_addr() == 0x77);

  /* Erro de barramento no primeiro acesso: devolvido sem tentar o outro. */

  mock_i2c_bus_reset();
  add_sensor(0x77, BMP280_CHIP_ID);
  mock_i2c_bus_fail_next(I2C_BUS_ERR_TIMEOUT);
  assert(bmp280_init() == I2C_BUS_ERR_TIMEOUT);
  assert(mock_i2c_bus_read_count() == 1);

  printf("test_init_errors: OK\n");
}

static void test_compensation(void)
{
  struct bmp280_sample s;

  mock_i2c_bus_reset();
  add_sensor(0x76, BMP280_CHIP_ID);
  assert(bmp280_init() == BMP280_OK);

  memset(&s, 0, sizeof(s));
  assert(bmp280_read(&s) == BMP280_OK);

  printf("  T = %ld (x0,01 C), p = %lu Pa\n",
         (long)s.temp_c_x100, (unsigned long)s.press_pa);

  assert(s.temp_c_x100 == 2508);
  assert(s.press_pa == 100656);

  /* A pressao fica a poucos Pa do resultado de 64 bits do datasheet */

  assert(s.press_pa >= 100653 - 5 && s.press_pa <= 100653 + 5);

  printf("test_compensation: OK\n");
}

static void test_read_errors(void)
{
  struct bmp280_sample s;

  mock_i2c_bus_reset();
  add_sensor(0x76, BMP280_CHIP_ID);
  assert(bmp280_init() == BMP280_OK);

  /* Erro de barramento: devolve o codigo e nao mexe na amostra */

  s.temp_c_x100 = -1;
  s.press_pa = 1;
  mock_i2c_bus_fail_next(I2C_BUS_ERR_NACK);
  assert(bmp280_read(&s) == I2C_BUS_ERR_NACK);
  assert(s.temp_c_x100 == -1 && s.press_pa == 1);

  /* Primeira medicao ainda nao pronta */

  mock_i2c_bus_set_regs(0x76, 0xF7, g_data_reset, sizeof(g_data_reset));
  assert(bmp280_read(&s) == BMP280_ERR_NO_DATA);
  assert(s.temp_c_x100 == -1);

  /* Assim que os dados chegam, a leitura volta a funcionar */

  mock_i2c_bus_set_regs(0x76, 0xF7, g_data, sizeof(g_data));
  assert(bmp280_read(&s) == BMP280_OK);
  assert(s.temp_c_x100 == 2508);

  /* sample NULL: BMP280_ERR_PARAM (nao mexe em g_bmp280_ready) */

  assert(bmp280_read(NULL) == BMP280_ERR_PARAM);

  printf("test_read_errors: OK\n");
}

static void test_reconfigure(void)
{
  struct bmp280_sample s;
  const uint8_t busy = 0x01;
  const uint8_t idle = 0x00;
  const uint8_t *log;

  mock_i2c_bus_reset();
  add_sensor(0x76, BMP280_CHIP_ID);
  assert(bmp280_init() == BMP280_OK);

  /* Soft reset seguido da configuracao completa */

  mock_i2c_bus_log_clear();
  assert(bmp280_reconfigure() == BMP280_OK);

  log = mock_i2c_bus_log();
  assert(mock_i2c_bus_log_len() == 6);
  assert(log[0] == 0xE0 && log[1] == 0xB6);
  assert(log[2] == 0xF5 && log[3] == 0xA0);
  assert(log[4] == 0xF4 && log[5] == 0x27);

  assert(bmp280_read(&s) == BMP280_OK);
  assert(s.temp_c_x100 == 2508);

  /* Copia da calibracao que nunca termina (im_update preso em 1) */

  mock_i2c_bus_set_regs(0x76, 0xF3, &busy, 1);
  assert(bmp280_reconfigure() == BMP280_ERR_RESET);
  assert(bmp280_read(&s) == BMP280_ERR_NOT_INIT);

  /* Sensor desconectado */

  mock_i2c_bus_reset();
  assert(bmp280_reconfigure() == BMP280_ERR_NOT_FOUND);

  /* Volta ao normal */

  add_sensor(0x76, BMP280_CHIP_ID);
  mock_i2c_bus_set_regs(0x76, 0xF3, &idle, 1);
  assert(bmp280_reconfigure() == BMP280_OK);
  assert(bmp280_read(&s) == BMP280_OK);

  printf("test_reconfigure: OK\n");
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int main(void)
{
  test_init_at_0x76();
  test_init_at_0x77();
  test_init_errors();
  test_compensation();
  test_read_errors();
  test_reconfigure();

  printf("Todos os testes do BMP280 passaram!\n");

  return 0;
}
