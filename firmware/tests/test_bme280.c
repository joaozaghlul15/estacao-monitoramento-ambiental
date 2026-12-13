/****************************************************************************
 * tests/test_bme280.c
 *
 *   Testes do driver do BME280 sobre o barramento I2C falso: procura do
 *   sensor em 0x76/0x77, chip ID, configuracao escrita, montagem dos
 *   valores brutos e compensacao.
 *
 *   Calibracao de temperatura e pressao e valores brutos: exemplo oficial
 *   da Bosch (datasheet do BMP280, BST-BMP280-DS001, secao 3.12, mesmas
 *   formulas do BME280):
 *     dig_T1..T3 = 27504, 26435, -1000            adc_T = 519888
 *     dig_P1..P9 = 36477, -10685, 3024, 2855, 140, -7, 15500, -14600, 6000
 *     adc_P = 415148
 *     Resultado do datasheet: T = 25,08 C (t_fine = 128422) e
 *     p = 100653,27 Pa (versao de 64 bits). A versao de 32 bits que usamos
 *     da 100656 Pa, 3 Pa acima: dentro da resolucao dela.
 *
 *   A umidade nao tem exemplo numerico no datasheet. Usamos coeficientes
 *   tipicos de um sensor real (dig_H1..H6 = 75, 362, 0, 313, 50, 30) e
 *   adc_H = 30000. A formula em ponto flutuante do datasheet (secao 4.2.3)
 *   da 55,0007 %RH; a de inteiros da 56317 / 1024 = 54,997 %RH, ou seja,
 *   5499 em centesimos.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "bme280.h"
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

static const uint8_t g_calib_h1 = 75;   /* 0xA1: dig_H1 */

/* 0xE1..0xE7: dig_H2 (2 bytes), dig_H3, e dig_H4/dig_H5 de 12 bits
 * dividindo 0xE5: H4 = 313 = 0x139 -> E4 = 0x13, E5[3:0] = 0x9;
 * H5 = 50 = 0x032 -> E6 = 0x03, E5[7:4] = 0x2. Por fim dig_H6. */

static const uint8_t g_calib_h[7] =
{
  0x6A, 0x01,   /* dig_H2 = 362 */
  0x00,         /* dig_H3 = 0   */
  0x13, 0x29,   /* dig_H4 = 313, nibble baixo de 0xE5 */
  0x03,         /* dig_H5 = 50, com o nibble alto de 0xE5 */
  0x1E          /* dig_H6 = 30  */
};

/* 0xF7..0xFE: adc_P = 415148 = 0x655AC, adc_T = 519888 = 0x7EED0,
 * adc_H = 30000 = 0x7530. Os 4 bits baixos de xlsb nao sao usados e
 * ficam com lixo de proposito. */

static const uint8_t g_data[8] =
{
  0x65, 0x5A, 0xC7,
  0x7E, 0xED, 0x0F,
  0x75, 0x30
};

/* Dados no valor de reset: medicao ainda nao feita */

static const uint8_t g_data_reset[8] =
{
  0x80, 0x00, 0x00,
  0x80, 0x00, 0x00,
  0x80, 0x00
};

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/* Coloca no barramento falso um BME280 calibrado com os dados acima. */

static void add_sensor(uint8_t addr, uint8_t chip_id)
{
  assert(mock_i2c_bus_add_device(addr) == 0);
  mock_i2c_bus_set_regs(addr, 0xD0, &chip_id, 1);
  mock_i2c_bus_set_regs(addr, 0x88, g_calib_tp, sizeof(g_calib_tp));
  mock_i2c_bus_set_regs(addr, 0xA1, &g_calib_h1, 1);
  mock_i2c_bus_set_regs(addr, 0xE1, g_calib_h, sizeof(g_calib_h));
  mock_i2c_bus_set_regs(addr, 0xF7, g_data, sizeof(g_data));
}

static void test_init_at_0x76(void)
{
  const uint8_t *log;

  mock_i2c_bus_reset();
  add_sensor(0x76, BME280_CHIP_ID);

  assert(bme280_init() == BME280_OK);
  assert(mock_i2c_bus_last_addr() == 0x76);

  /* ctrl_hum = x1; config = 1000 ms, sem filtro; ctrl_meas = T x1,
   * P x1, modo normal. ctrl_hum antes de ctrl_meas. */

  assert(mock_i2c_bus_get_reg(0x76, 0xF2) == 0x01);
  assert(mock_i2c_bus_get_reg(0x76, 0xF5) == 0xA0);
  assert(mock_i2c_bus_get_reg(0x76, 0xF4) == 0x27);

  log = mock_i2c_bus_log();
  assert(mock_i2c_bus_log_len() == 6);
  assert(log[0] == 0xF2 && log[2] == 0xF5 && log[4] == 0xF4);

  printf("test_init_at_0x76: OK\n");
}

static void test_init_at_0x77(void)
{
  struct bme280_sample s;

  mock_i2c_bus_reset();
  add_sensor(0x77, BME280_CHIP_ID);

  assert(bme280_init() == BME280_OK);
  assert(mock_i2c_bus_get_reg(0x77, 0xF4) == 0x27);

  assert(bme280_read(&s) == BME280_OK);
  assert(mock_i2c_bus_last_addr() == 0x77);

  printf("test_init_at_0x77: OK\n");
}

static void test_init_errors(void)
{
  struct bme280_sample s;

  /* Ninguem no barramento */

  mock_i2c_bus_reset();
  assert(bme280_init() == BME280_ERR_NOT_FOUND);
  assert(bme280_read(&s) == BME280_ERR_NOT_INIT);

  /* Um BMP280 (sem umidade) no lugar do BME280 */

  mock_i2c_bus_reset();
  add_sensor(0x76, 0x58);
  assert(bme280_init() == BME280_ERR_CHIP_ID);
  assert(mock_i2c_bus_write_count() == 0);
  assert(bme280_read(&s) == BME280_ERR_NOT_INIT);

  /* Erro de barramento no primeiro acesso: devolvido como veio, sem
   * tentar o outro endereco. */

  mock_i2c_bus_reset();
  add_sensor(0x77, BME280_CHIP_ID);
  mock_i2c_bus_fail_next(I2C_BUS_ERR_TIMEOUT);
  assert(bme280_init() == I2C_BUS_ERR_TIMEOUT);
  assert(mock_i2c_bus_read_count() == 1);

  printf("test_init_errors: OK\n");
}

static void test_compensation(void)
{
  struct bme280_sample s;

  mock_i2c_bus_reset();
  add_sensor(0x76, BME280_CHIP_ID);
  assert(bme280_init() == BME280_OK);

  memset(&s, 0, sizeof(s));
  assert(bme280_read(&s) == BME280_OK);

  printf("  T = %ld (x0,01 C), UR = %lu (x0,01 %%), p = %lu Pa\n",
         (long)s.temp_c_x100, (unsigned long)s.hum_x100,
         (unsigned long)s.press_pa);

  assert(s.temp_c_x100 == 2508);
  assert(s.press_pa == 100656);
  assert(s.hum_x100 == 5499);

  /* A pressao fica a poucos Pa do resultado de 64 bits do datasheet */

  assert(s.press_pa >= 100653 - 5 && s.press_pa <= 100653 + 5);

  printf("test_compensation: OK\n");
}

static void test_read_errors(void)
{
  struct bme280_sample s;

  mock_i2c_bus_reset();
  add_sensor(0x76, BME280_CHIP_ID);
  assert(bme280_init() == BME280_OK);

  /* Erro de barramento: devolve o codigo e nao mexe na amostra */

  s.temp_c_x100 = -1;
  s.hum_x100 = 1;
  s.press_pa = 1;
  mock_i2c_bus_fail_next(I2C_BUS_ERR_NACK);
  assert(bme280_read(&s) == I2C_BUS_ERR_NACK);
  assert(s.temp_c_x100 == -1 && s.hum_x100 == 1 && s.press_pa == 1);

  /* Primeira medicao ainda nao pronta */

  mock_i2c_bus_set_regs(0x76, 0xF7, g_data_reset, sizeof(g_data_reset));
  assert(bme280_read(&s) == BME280_ERR_NO_DATA);
  assert(s.temp_c_x100 == -1);

  /* Assim que os dados chegam, a leitura volta a funcionar */

  mock_i2c_bus_set_regs(0x76, 0xF7, g_data, sizeof(g_data));
  assert(bme280_read(&s) == BME280_OK);
  assert(s.temp_c_x100 == 2508);

  printf("test_read_errors: OK\n");
}

static void test_reconfigure(void)
{
  struct bme280_sample s;
  const uint8_t busy = 0x01;
  const uint8_t idle = 0x00;
  const uint8_t *log;

  mock_i2c_bus_reset();
  add_sensor(0x76, BME280_CHIP_ID);
  assert(bme280_init() == BME280_OK);

  /* Soft reset seguido da configuracao completa */

  mock_i2c_bus_log_clear();
  assert(bme280_reconfigure() == BME280_OK);

  log = mock_i2c_bus_log();
  assert(mock_i2c_bus_log_len() == 8);
  assert(log[0] == 0xE0 && log[1] == 0xB6);
  assert(log[2] == 0xF2 && log[4] == 0xF5 && log[6] == 0xF4);
  assert(bme280_read(&s) == BME280_OK);
  assert(s.temp_c_x100 == 2508);

  /* Copia da calibracao que nunca termina (im_update preso em 1) */

  mock_i2c_bus_set_regs(0x76, 0xF3, &busy, 1);
  assert(bme280_reconfigure() == BME280_ERR_RESET);
  assert(bme280_read(&s) == BME280_ERR_NOT_INIT);

  /* Sensor desconectado */

  mock_i2c_bus_reset();
  assert(bme280_reconfigure() == BME280_ERR_NOT_FOUND);

  /* Volta ao normal */

  add_sensor(0x76, BME280_CHIP_ID);
  mock_i2c_bus_set_regs(0x76, 0xF3, &idle, 1);
  assert(bme280_reconfigure() == BME280_OK);
  assert(bme280_read(&s) == BME280_OK);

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

  printf("Todos os testes do BME280 passaram!\n");

  return 0;
}
