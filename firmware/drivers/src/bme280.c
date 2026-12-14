/****************************************************************************
 * drivers/src/bme280.c
 *
 *   Implementacao do driver do BME280 (ver bme280.h). Registradores,
 *   calibracao e formulas de compensacao seguem o datasheet da Bosch
 *   (BST-BME280-DS002): secao 5.4 (mapa de registradores), tabela 16
 *   (calibracao) e secao 4.2.3 (compensacao em inteiros de 32 bits).
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stddef.h>

#include "bme280.h"
#include "board.h"
#include "i2c_bus.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Registradores */

#define BME280_REG_CALIB_TP     0x88  /* dig_T1 .. dig_P9 (24 bytes) */
#define BME280_REG_CALIB_H1     0xA1  /* dig_H1 (1 byte) */
#define BME280_REG_ID           0xD0
#define BME280_REG_RESET        0xE0
#define BME280_REG_CALIB_H2     0xE1  /* dig_H2 .. dig_H6 (7 bytes) */
#define BME280_REG_CTRL_HUM     0xF2
#define BME280_REG_STATUS       0xF3
#define BME280_REG_CTRL_MEAS    0xF4
#define BME280_REG_CONFIG       0xF5
#define BME280_REG_DATA         0xF7  /* press(3) temp(3) hum(2) */

#define BME280_CALIB_TP_LEN     24
#define BME280_CALIB_H_LEN      7
#define BME280_DATA_LEN         8

/* Valor que, escrito em reset, reinicia o sensor como no power-on */

#define BME280_RESET_CMD        0xB6

/* status: im_update = 1 enquanto a calibracao e copiada da NVM */

#define BME280_STATUS_IM_UPDATE 0x01

/* Sobreamostragem (osrs_x): 001 = x1. Modo: 11 = normal. */

#define BME280_OSRS_X1          0x01
#define BME280_MODE_NORMAL      0x03

/* ctrl_meas = osrs_t[7:5] | osrs_p[4:2] | mode[1:0] */

#define BME280_CTRL_MEAS_VALUE  ((BME280_OSRS_X1 << 5) | \
                                 (BME280_OSRS_X1 << 2) | \
                                 BME280_MODE_NORMAL)

/* config = t_sb[7:5] | filter[4:2] | spi3w_en[0]
 * t_sb = 101 (1000 ms entre medicoes), filtro desligado, sem SPI 3 fios.
 * Uma medicao por segundo basta para o periodo de leitura de 2 s. */

#define BME280_CONFIG_VALUE     (0x05 << 5)

/* Valores brutos que o sensor devolve quando a medicao foi pulada ou
 * ainda nao aconteceu (registradores no valor de reset). */

#define BME280_ADC_TP_SKIPPED   0x80000
#define BME280_ADC_H_SKIPPED    0x8000

/* Leituras do status esperando o fim do soft reset. A copia da NVM leva
 * cerca de 2 ms; cada leitura leva cerca de 0,3 ms a 100 kHz, entao 50
 * leituras dao mais de 10 ms de folga. */

#define BME280_RESET_POLL_MAX   50

/****************************************************************************
 * Private Types
 ****************************************************************************/

/* Coeficientes de calibracao, gravados na fabrica em cada sensor. */

struct bme280_calib
{
  uint16_t dig_t1;
  int16_t  dig_t2;
  int16_t  dig_t3;

  uint16_t dig_p1;
  int16_t  dig_p2;
  int16_t  dig_p3;
  int16_t  dig_p4;
  int16_t  dig_p5;
  int16_t  dig_p6;
  int16_t  dig_p7;
  int16_t  dig_p8;
  int16_t  dig_p9;

  uint8_t  dig_h1;
  int16_t  dig_h2;
  uint8_t  dig_h3;
  int16_t  dig_h4;
  int16_t  dig_h5;
  int8_t   dig_h6;
};

/****************************************************************************
 * Private Data
 ****************************************************************************/

static struct bme280_calib g_bme280_calib;

static uint8_t g_bme280_addr;    /* endereco em que o sensor respondeu */
static uint8_t g_bme280_ready;   /* 1 depois de um init com sucesso */

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/* Inteiros de 16 bits em little-endian (LSB primeiro), como na tabela de
 * calibracao. */

static uint16_t bme280_u16_le(const uint8_t *p)
{
  return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static int16_t bme280_s16_le(const uint8_t *p)
{
  return (int16_t)bme280_u16_le(p);
}

static int bme280_write_reg(uint8_t reg, uint8_t value)
{
  uint8_t buf[2];

  buf[0] = reg;
  buf[1] = value;
  return i2c_bus_write(g_bme280_addr, buf, 2);
}

/* Procura o sensor nos dois enderecos possiveis e confere o chip ID. Um
 * NACK no primeiro endereco so significa "tente o outro"; outro erro de
 * barramento e devolvido na hora. */

static int bme280_probe(void)
{
  static const uint8_t addrs[2] =
    {
      BOARD_I2C_ADDR_BME280,
      BOARD_I2C_ADDR_BME280_ALT
    };

  uint8_t id;
  int ret;
  int i;

  for (i = 0; i < 2; i++)
    {
      ret = i2c_bus_read_reg(addrs[i], BME280_REG_ID, &id, 1);
      if (ret == I2C_BUS_ERR_NACK)
        {
          continue;
        }

      if (ret != I2C_BUS_OK)
        {
          return ret;
        }

      g_bme280_addr = addrs[i];
      return id == BME280_CHIP_ID ? BME280_OK : BME280_ERR_CHIP_ID;
    }

  return BME280_ERR_NOT_FOUND;
}

/* Le os dois blocos de calibracao e monta os coeficientes. dig_H4 e
 * dig_H5 sao de 12 bits e dividem o registrador 0xE5:
 *   dig_H4 = 0xE4[7:0] << 4 | 0xE5[3:0]
 *   dig_H5 = 0xE6[7:0] << 4 | 0xE5[7:4]
 * Os dois sao com sinal: o byte alto e convertido para int8_t antes do
 * deslocamento para levar o sinal junto. */

static int bme280_read_calib(void)
{
  uint8_t tp[BME280_CALIB_TP_LEN];
  uint8_t h[BME280_CALIB_H_LEN];
  struct bme280_calib *c = &g_bme280_calib;
  int ret;

  ret = i2c_bus_read_reg(g_bme280_addr, BME280_REG_CALIB_TP,
                         tp, BME280_CALIB_TP_LEN);
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  ret = i2c_bus_read_reg(g_bme280_addr, BME280_REG_CALIB_H1,
                         &c->dig_h1, 1);
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  ret = i2c_bus_read_reg(g_bme280_addr, BME280_REG_CALIB_H2,
                         h, BME280_CALIB_H_LEN);
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  c->dig_t1 = bme280_u16_le(&tp[0]);
  c->dig_t2 = bme280_s16_le(&tp[2]);
  c->dig_t3 = bme280_s16_le(&tp[4]);

  c->dig_p1 = bme280_u16_le(&tp[6]);
  c->dig_p2 = bme280_s16_le(&tp[8]);
  c->dig_p3 = bme280_s16_le(&tp[10]);
  c->dig_p4 = bme280_s16_le(&tp[12]);
  c->dig_p5 = bme280_s16_le(&tp[14]);
  c->dig_p6 = bme280_s16_le(&tp[16]);
  c->dig_p7 = bme280_s16_le(&tp[18]);
  c->dig_p8 = bme280_s16_le(&tp[20]);
  c->dig_p9 = bme280_s16_le(&tp[22]);

  c->dig_h2 = bme280_s16_le(&h[0]);
  c->dig_h3 = h[2];
  c->dig_h4 = (int16_t)(((int16_t)(int8_t)h[3] * 16) | (h[4] & 0x0F));
  c->dig_h5 = (int16_t)(((int16_t)(int8_t)h[5] * 16) | (h[4] >> 4));
  c->dig_h6 = (int8_t)h[6];

  return BME280_OK;
}

/* Configura a medicao. ctrl_hum so passa a valer depois de uma escrita
 * em ctrl_meas (datasheet 5.4.3), por isso a ordem importa. */

static int bme280_configure(void)
{
  int ret;

  ret = bme280_write_reg(BME280_REG_CTRL_HUM, BME280_OSRS_X1);
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  /* config deve ser escrito com o sensor em sleep: depois do power-on ou
   * do reset ele esta em sleep, e so o ctrl_meas a seguir liga o modo
   * normal. */

  ret = bme280_write_reg(BME280_REG_CONFIG, BME280_CONFIG_VALUE);
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  return bme280_write_reg(BME280_REG_CTRL_MEAS, BME280_CTRL_MEAS_VALUE);
}

/* Compensacao da Bosch (datasheet 4.2.3), copiada sem mudar a ordem das
 * operacoes para dar exatamente o mesmo resultado da referencia. Os >>
 * de numeros negativos sao aritmeticos no gcc, como a Bosch supoe. */

/* Temperatura em centesimos de C. Devolve tambem t_fine, a "temperatura
 * fina" que entra na compensacao da pressao e da umidade. */

static int32_t bme280_compensate_t(int32_t adc_t, int32_t *t_fine)
{
  const struct bme280_calib *c = &g_bme280_calib;
  int32_t var1;
  int32_t var2;

  var1 = ((((adc_t >> 3) - ((int32_t)c->dig_t1 << 1))) *
          ((int32_t)c->dig_t2)) >> 11;
  var2 = (((((adc_t >> 4) - ((int32_t)c->dig_t1)) *
            ((adc_t >> 4) - ((int32_t)c->dig_t1))) >> 12) *
          ((int32_t)c->dig_t3)) >> 14;

  *t_fine = var1 + var2;
  return (*t_fine * 5 + 128) >> 8;
}

/* Pressao em Pa, versao de 32 bits (a de 64 bits precisaria da divisao
 * __aeabi_ldivmod da libgcc). Resolucao de 1 Pa, suficiente aqui. */

static uint32_t bme280_compensate_p(int32_t adc_p, int32_t t_fine)
{
  const struct bme280_calib *c = &g_bme280_calib;
  int32_t var1;
  int32_t var2;
  uint32_t p;

  var1 = (t_fine >> 1) - (int32_t)64000;
  var2 = (((var1 >> 2) * (var1 >> 2)) >> 11) * ((int32_t)c->dig_p6);
  var2 = var2 + ((var1 * ((int32_t)c->dig_p5)) << 1);
  var2 = (var2 >> 2) + (((int32_t)c->dig_p4) << 16);
  var1 = (((c->dig_p3 * (((var1 >> 2) * (var1 >> 2)) >> 13)) >> 3) +
          ((((int32_t)c->dig_p2) * var1) >> 1)) >> 18;
  var1 = ((((32768 + var1)) * ((int32_t)c->dig_p1)) >> 15);

  if (var1 == 0)
    {
      return 0;  /* evita divisao por zero (calibracao invalida) */
    }

  p = (((uint32_t)(((int32_t)1048576) - adc_p) - (var2 >> 12))) * 3125;
  if (p < 0x80000000)
    {
      p = (p << 1) / ((uint32_t)var1);
    }
  else
    {
      p = (p / (uint32_t)var1) * 2;
    }

  var1 = (((int32_t)c->dig_p9) *
          ((int32_t)(((p >> 3) * (p >> 3)) >> 13))) >> 12;
  var2 = (((int32_t)(p >> 2)) * ((int32_t)c->dig_p8)) >> 13;
  p = (uint32_t)((int32_t)p + ((var1 + var2 + c->dig_p7) >> 4));

  return p;
}

/* Umidade em formato Q22.10 (%RH * 1024): 47445 = 47445 / 1024 =
 * 46,333 %RH. Limitada a 0..100 %. */

static uint32_t bme280_compensate_h(int32_t adc_h, int32_t t_fine)
{
  const struct bme280_calib *c = &g_bme280_calib;
  int32_t v;

  v = (t_fine - ((int32_t)76800));
  v = (((((adc_h << 14) - (((int32_t)c->dig_h4) << 20) -
          (((int32_t)c->dig_h5) * v)) + ((int32_t)16384)) >> 15) *
       (((((((v * ((int32_t)c->dig_h6)) >> 10) *
            (((v * ((int32_t)c->dig_h3)) >> 11) + ((int32_t)32768))) >> 10) +
          ((int32_t)2097152)) * ((int32_t)c->dig_h2) + 8192) >> 14));
  v = (v - (((((v >> 15) * (v >> 15)) >> 7) * ((int32_t)c->dig_h1)) >> 4));
  v = (v < 0 ? 0 : v);
  v = (v > 419430400 ? 419430400 : v);

  return (uint32_t)(v >> 12);
}

/* Espera o sensor terminar de copiar a calibracao da NVM (im_update = 0).
 * Uma leitura que falhe durante o reset conta como "ainda nao terminou". */

static int bme280_wait_nvm(void)
{
  uint8_t status;
  int ret = I2C_BUS_OK;
  int i;

  for (i = 0; i < BME280_RESET_POLL_MAX; i++)
    {
      ret = i2c_bus_read_reg(g_bme280_addr, BME280_REG_STATUS, &status, 1);
      if (ret == I2C_BUS_OK && (status & BME280_STATUS_IM_UPDATE) == 0)
        {
          return BME280_OK;
        }
    }

  return ret != I2C_BUS_OK ? ret : BME280_ERR_RESET;
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int bme280_init(void)
{
  int ret;

  g_bme280_ready = 0;

  ret = bme280_probe();
  if (ret != BME280_OK)
    {
      return ret;
    }

  ret = bme280_wait_nvm();
  if (ret != BME280_OK)
    {
      return ret;
    }

  ret = bme280_read_calib();
  if (ret != BME280_OK)
    {
      return ret;
    }

  ret = bme280_configure();
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  g_bme280_ready = 1;
  return BME280_OK;
}

int bme280_reconfigure(void)
{
  int ret;

  g_bme280_ready = 0;

  ret = bme280_probe();
  if (ret != BME280_OK)
    {
      return ret;
    }

  ret = bme280_write_reg(BME280_REG_RESET, BME280_RESET_CMD);
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  ret = bme280_wait_nvm();
  if (ret != BME280_OK)
    {
      return ret;
    }

  return bme280_init();
}

int bme280_read(struct bme280_sample *sample)
{
  uint8_t d[BME280_DATA_LEN];
  int32_t adc_p;
  int32_t adc_t;
  int32_t adc_h;
  int32_t t_fine;
  int ret;

  if (!g_bme280_ready)
    {
      return BME280_ERR_NOT_INIT;
    }

  ret = i2c_bus_read_reg(g_bme280_addr, BME280_REG_DATA, d,
                         BME280_DATA_LEN);
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  /* press e temp: msb[19:12] lsb[11:4] xlsb[7:4] -> 20 bits
   * hum: msb[15:8] lsb[7:0] -> 16 bits */

  adc_p = ((int32_t)d[0] << 12) | ((int32_t)d[1] << 4) | (d[2] >> 4);
  adc_t = ((int32_t)d[3] << 12) | ((int32_t)d[4] << 4) | (d[5] >> 4);
  adc_h = ((int32_t)d[6] << 8) | d[7];

  if (adc_t == BME280_ADC_TP_SKIPPED || adc_p == BME280_ADC_TP_SKIPPED ||
      adc_h == BME280_ADC_H_SKIPPED)
    {
      return BME280_ERR_NO_DATA;
    }

  /* Umidade em centesimos de %: Q22.10 * 100 / 1024. Cabe em 32 bits
   * (maximo 102400 * 100). */

  sample->temp_c_x100 = bme280_compensate_t(adc_t, &t_fine);
  sample->press_pa = bme280_compensate_p(adc_p, t_fine);
  sample->hum_x100 = (bme280_compensate_h(adc_h, t_fine) * 100) >> 10;

  return BME280_OK;
}
