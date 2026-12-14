/****************************************************************************
 * drivers/src/aht20.c
 *
 *   Implementacao do driver do AHT20 (ver aht20.h). Protocolo do fabricante
 *   (ASAIR): init = BE 08 00; disparo = AC 33 00; depois de ~80 ms le-se 6
 *   bytes sem enviar registrador (leitura pura): status, umidade (20 bits)
 *   e temperatura (20 bits).
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stddef.h>
#include <stdint.h>

#include "aht20.h"
#include "i2c_bus.h"
#include "arduino.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define AHT20_CMD_INIT        0xBE
#define AHT20_CMD_TRIGGER     0xAC

#define AHT20_STATUS_BUSY     0x80  /* bit 7: medindo */
#define AHT20_STATUS_CAL      0x08  /* bit 3: calibrado */

#define AHT20_INIT_DELAY_MS   10
#define AHT20_POLL_DELAY_MS   10
#define AHT20_POLL_MAX        10

#define AHT20_READ_LEN        6

/****************************************************************************
 * Private Data
 ****************************************************************************/

static uint8_t g_aht20_ready;   /* 1 depois de um init com sucesso */

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static int aht20_send_cmd(uint8_t cmd, uint8_t a, uint8_t b)
{
  uint8_t buf[3];

  buf[0] = cmd;
  buf[1] = a;
  buf[2] = b;
  return i2c_bus_write(AHT20_I2C_ADDR, buf, 3);
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int aht20_init(void)
{
  uint8_t status;
  int ret;
  int i;

  g_aht20_ready = 0;

  ret = i2c_bus_read(AHT20_I2C_ADDR, &status, 1);
  if (ret == I2C_BUS_ERR_NACK)
    {
      return AHT20_ERR_NOT_FOUND;
    }

  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  if ((status & AHT20_STATUS_CAL) == 0)
    {
      ret = aht20_send_cmd(AHT20_CMD_INIT, 0x08, 0x00);
      if (ret != I2C_BUS_OK)
        {
          return ret;
        }

      delay(AHT20_INIT_DELAY_MS);

      for (i = 0; i < AHT20_POLL_MAX; i++)
        {
          ret = i2c_bus_read(AHT20_I2C_ADDR, &status, 1);
          if (ret != I2C_BUS_OK)
            {
              return ret;
            }

          if ((status & AHT20_STATUS_CAL) != 0)
            {
              break;
            }

          delay(AHT20_POLL_DELAY_MS);
        }

      if ((status & AHT20_STATUS_CAL) == 0)
        {
          return AHT20_ERR_BUSY;
        }
    }

  g_aht20_ready = 1;
  return AHT20_OK;
}

int aht20_start(void)
{
  if (!g_aht20_ready)
    {
      return AHT20_ERR_NOT_INIT;
    }

  return aht20_send_cmd(AHT20_CMD_TRIGGER, 0x33, 0x00);
}

int aht20_collect(struct aht20_sample *sample)
{
  uint8_t d[AHT20_READ_LEN];
  uint32_t raw_h;
  uint32_t raw_t;
  int ret;

  if (sample == NULL)
    {
      return AHT20_ERR_PARAM;
    }

  if (!g_aht20_ready)
    {
      return AHT20_ERR_NOT_INIT;
    }

  ret = i2c_bus_read(AHT20_I2C_ADDR, d, AHT20_READ_LEN);
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  if ((d[0] & AHT20_STATUS_BUSY) != 0)
    {
      return AHT20_ERR_BUSY;
    }

  /* d[1] d[2] d[3][7:4] = umidade; d[3][3:0] d[4] d[5] = temperatura */

  raw_h = ((uint32_t)d[1] << 12) |
          ((uint32_t)d[2] << 4) |
          ((uint32_t)d[3] >> 4);
  raw_t = ((uint32_t)(d[3] & 0x0F) << 16) |
          ((uint32_t)d[4] << 8) |
          (uint32_t)d[5];

  /* UR = raw_h / 2^20 * 100 %  ->  centesimos: raw_h * 625 / 2^16
   * T  = raw_t / 2^20 * 200 - 50 C  ->  raw_t * 625 / 2^15 - 5000 */

  sample->hum_x100 = (raw_h * 625u + 32768u) >> 16;
  sample->temp_c_x100 = (int32_t)((raw_t * 625u) >> 15) - 5000;

  return AHT20_OK;
}

int aht20_read(struct aht20_sample *sample)
{
  int ret;
  int i;

  if (sample == NULL)
    {
      return AHT20_ERR_PARAM;
    }

  ret = aht20_start();
  if (ret != AHT20_OK)
    {
      return ret;
    }

  delay(AHT20_MEAS_TIME_MS);

  for (i = 0; i < AHT20_POLL_MAX; i++)
    {
      ret = aht20_collect(sample);
      if (ret != AHT20_ERR_BUSY)
        {
          return ret;
        }

      delay(AHT20_POLL_DELAY_MS);
    }

  return AHT20_ERR_BUSY;
}
