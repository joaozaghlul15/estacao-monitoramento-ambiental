/****************************************************************************
 * drivers/src/bmp280.c
 *
 * Driver do BMP280. Compensacao de temperatura e pressao conforme o
 * datasheet Bosch BST-BMP280-DS001.
 ****************************************************************************/

#include <stddef.h>
#include <stdint.h>

#include "bmp280.h"
#include "board.h"
#include "i2c_bus.h"

/****************************************************************************
 * Registradores e configuracao
 ****************************************************************************/

#define BMP280_REG_CALIB_TP       0x88
#define BMP280_REG_ID             0xD0
#define BMP280_REG_RESET          0xE0
#define BMP280_REG_STATUS         0xF3
#define BMP280_REG_CTRL_MEAS      0xF4
#define BMP280_REG_CONFIG         0xF5
#define BMP280_REG_DATA           0xF7

#define BMP280_CALIB_TP_LEN       24
#define BMP280_DATA_LEN           6

#define BMP280_RESET_CMD          0xB6
#define BMP280_STATUS_IM_UPDATE   0x01
#define BMP280_RESET_POLL_MAX     50

#define BMP280_OSRS_X1            0x01
#define BMP280_MODE_NORMAL        0x03

#define BMP280_CTRL_MEAS_VALUE    ((BMP280_OSRS_X1 << 5) | \
                                   (BMP280_OSRS_X1 << 2) | \
                                   BMP280_MODE_NORMAL)

/* t_sb = 1000 ms, filtro desligado, SPI de 3 fios desabilitado. */
#define BMP280_CONFIG_VALUE       (0x05 << 5)

#define BMP280_ADC_SKIPPED        0x80000

/****************************************************************************
 * Tipos e estado privado
 ****************************************************************************/

struct bmp280_calib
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
};

static struct bmp280_calib g_bmp280_calib;
static uint8_t g_bmp280_addr;
static uint8_t g_bmp280_ready;

/****************************************************************************
 * Funcoes privadas
 ****************************************************************************/

static uint16_t bmp280_u16_le(const uint8_t *p)
{
  return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static int16_t bmp280_s16_le(const uint8_t *p)
{
  return (int16_t)bmp280_u16_le(p);
}

static int bmp280_write_reg(uint8_t reg, uint8_t value)
{
  uint8_t buf[2];

  buf[0] = reg;
  buf[1] = value;

  return i2c_bus_write(g_bmp280_addr, buf, 2);
}

static int bmp280_probe(void)
{
  static const uint8_t addrs[2] =
  {
    BOARD_I2C_ADDR_BME280,
    BOARD_I2C_ADDR_BME280_ALT
  };

  uint8_t id;
  int ret;
  int i;
  int saw_other_id = 0;

  for (i = 0; i < 2; i++)
    {
      ret = i2c_bus_read_reg(addrs[i], BMP280_REG_ID, &id, 1);

      if (ret == I2C_BUS_ERR_NACK)
        {
          continue;
        }

      if (ret != I2C_BUS_OK)
        {
          return ret;
        }

      if (id == BMP280_CHIP_ID)
        {
          g_bmp280_addr = addrs[i];
          return BMP280_OK;
        }

      saw_other_id = 1;
    }

  return saw_other_id ? BMP280_ERR_CHIP_ID : BMP280_ERR_NOT_FOUND;
}

static int bmp280_read_calib(void)
{
  uint8_t tp[BMP280_CALIB_TP_LEN];
  struct bmp280_calib *c = &g_bmp280_calib;
  int ret;

  ret = i2c_bus_read_reg(g_bmp280_addr, BMP280_REG_CALIB_TP,
                         tp, BMP280_CALIB_TP_LEN);
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  c->dig_t1 = bmp280_u16_le(&tp[0]);
  c->dig_t2 = bmp280_s16_le(&tp[2]);
  c->dig_t3 = bmp280_s16_le(&tp[4]);

  c->dig_p1 = bmp280_u16_le(&tp[6]);
  c->dig_p2 = bmp280_s16_le(&tp[8]);
  c->dig_p3 = bmp280_s16_le(&tp[10]);
  c->dig_p4 = bmp280_s16_le(&tp[12]);
  c->dig_p5 = bmp280_s16_le(&tp[14]);
  c->dig_p6 = bmp280_s16_le(&tp[16]);
  c->dig_p7 = bmp280_s16_le(&tp[18]);
  c->dig_p8 = bmp280_s16_le(&tp[20]);
  c->dig_p9 = bmp280_s16_le(&tp[22]);

  return BMP280_OK;
}

static int bmp280_configure(void)
{
  int ret;

  ret = bmp280_write_reg(BMP280_REG_CONFIG, BMP280_CONFIG_VALUE);
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  return bmp280_write_reg(BMP280_REG_CTRL_MEAS,
                          BMP280_CTRL_MEAS_VALUE);
}


/* Espera o sensor terminar de copiar a calibracao da NVM (im_update = 0).
 * Uma leitura que falhe durante o reset conta como "ainda nao terminou";
 * se o erro persistir alem do limite, o erro I2C e devolvido. */

static int bmp280_wait_nvm(void)
{
  uint8_t status;
  int ret = I2C_BUS_OK;
  int i;

  for (i = 0; i < BMP280_RESET_POLL_MAX; i++)
    {
      ret = i2c_bus_read_reg(g_bmp280_addr, BMP280_REG_STATUS,
                             &status, 1);

      if (ret == I2C_BUS_OK && (status & BMP280_STATUS_IM_UPDATE) == 0)
        {
          return BMP280_OK;
        }
    }

  return ret != I2C_BUS_OK ? ret : BMP280_ERR_RESET;
}

/* Temperatura em centesimos de grau Celsius. */
static int32_t bmp280_compensate_t(int32_t adc_t, int32_t *t_fine)
{
  const struct bmp280_calib *c = &g_bmp280_calib;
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

/* Pressao em Pa, usando a variante de compensacao inteira de 32 bits. */
static uint32_t bmp280_compensate_p(int32_t adc_p, int32_t t_fine)
{
  const struct bmp280_calib *c = &g_bmp280_calib;
  int32_t var1;
  int32_t var2;
  uint32_t p;

  var1 = (t_fine >> 1) - (int32_t)64000;
  var2 = (((var1 >> 2) * (var1 >> 2)) >> 11) *
         ((int32_t)c->dig_p6);
  var2 = var2 + ((var1 * ((int32_t)c->dig_p5)) << 1);
  var2 = (var2 >> 2) + (((int32_t)c->dig_p4) << 16);

  var1 = (((c->dig_p3 *
            (((var1 >> 2) * (var1 >> 2)) >> 13)) >> 3) +
          ((((int32_t)c->dig_p2) * var1) >> 1)) >> 18;

  var1 = ((((32768 + var1)) * ((int32_t)c->dig_p1)) >> 15);

  if (var1 == 0)
    {
      return 0;
    }

  p = (((uint32_t)(((int32_t)1048576) - adc_p) -
        (var2 >> 12))) * 3125;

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

  var2 = (((int32_t)(p >> 2)) *
          ((int32_t)c->dig_p8)) >> 13;

  p = (uint32_t)((int32_t)p +
                 ((var1 + var2 + c->dig_p7) >> 4));

  return p;
}

/****************************************************************************
 * Funcoes publicas
 ****************************************************************************/

int bmp280_init(void)
{
  int ret;

  g_bmp280_ready = 0;

  ret = bmp280_probe();
  if (ret != BMP280_OK)
    {
      return ret;
    }

  ret = bmp280_wait_nvm();
  if (ret != BMP280_OK)
    {
      return ret;
    }

  ret = bmp280_read_calib();
  if (ret != BMP280_OK)
    {
      return ret;
    }

  ret = bmp280_configure();
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  g_bmp280_ready = 1;

  return BMP280_OK;
}

int bmp280_reconfigure(void)
{
  int ret;

  g_bmp280_ready = 0;

  ret = bmp280_probe();
  if (ret != BMP280_OK)
    {
      return ret;
    }

  ret = bmp280_write_reg(BMP280_REG_RESET, BMP280_RESET_CMD);
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  ret = bmp280_wait_nvm();
  if (ret != BMP280_OK)
    {
      return ret;
    }

  return bmp280_init();
}

int bmp280_read(struct bmp280_sample *sample)
{
  uint8_t d[BMP280_DATA_LEN];
  int32_t adc_p;
  int32_t adc_t;
  int32_t t_fine;
  int ret;

  if (sample == NULL)
    {
      return BMP280_ERR_PARAM;
    }

  if (!g_bmp280_ready)
    {
      return BMP280_ERR_NOT_INIT;
    }

  ret = i2c_bus_read_reg(g_bmp280_addr, BMP280_REG_DATA,
                         d, BMP280_DATA_LEN);
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  /* BMP280: press[19:0] seguido de temp[19:0]. */
  adc_p = ((int32_t)d[0] << 12) |
          ((int32_t)d[1] << 4) |
          (d[2] >> 4);

  adc_t = ((int32_t)d[3] << 12) |
          ((int32_t)d[4] << 4) |
          (d[5] >> 4);

  if (adc_t == BMP280_ADC_SKIPPED ||
      adc_p == BMP280_ADC_SKIPPED)
    {
      return BMP280_ERR_NO_DATA;
    }

  sample->temp_c_x100 = bmp280_compensate_t(adc_t, &t_fine);
  sample->press_pa = bmp280_compensate_p(adc_p, t_fine);

  return BMP280_OK;
}
