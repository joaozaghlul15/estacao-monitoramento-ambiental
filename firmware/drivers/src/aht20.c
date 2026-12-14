/****************************************************************************
 * drivers/src/aht20.c
 *
 *   Implementacao do driver do AHT20 (ver aht20.h). Protocolo conforme o
 *   datasheet da ASAIR (AHT20 datasheet v1.0):
 *     0xBE 0x08 0x00 -> inicializa/calibra o sensor
 *     0xAC 0x33 0x00 -> dispara uma medicao (resultado pronto em 80 ms)
 *     leitura apos trigger -> 6 bytes (status + 5 dados; o CRC e o 7o
 *     byte, nao verificado aqui)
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

#define AHT20_STATUS_BUSY     0x80
#define AHT20_STATUS_CAL      0x08

#define AHT20_INIT_DELAY_MS   10
#define AHT20_MEAS_DELAY_MS   80
#define AHT20_POLL_DELAY_MS   10
#define AHT20_POLL_MAX        10

#define AHT20_READ_LEN        6

/****************************************************************************
 * Private Data
 ****************************************************************************/

static uint8_t g_aht20_ready;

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

int aht20_read(struct aht20_sample *sample)
{
  uint8_t d[AHT20_READ_LEN];
  uint32_t raw_h;
  uint32_t raw_t;
  int ret;
  int i;

  if (sample == NULL)
    {
      return AHT20_ERR_PARAM;
    }

  if (!g_aht20_ready)
    {
      return AHT20_ERR_NOT_INIT;
    }

  ret = aht20_send_cmd(AHT20_CMD_TRIGGER, 0x33, 0x00);
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  delay(AHT20_MEAS_DELAY_MS);

  for (i = 0; i < AHT20_POLL_MAX; i++)
    {
      ret = i2c_bus_read(AHT20_I2C_ADDR, d, AHT20_READ_LEN);
      if (ret != I2C_BUS_OK)
        {
          return ret;
        }

      if ((d[0] & AHT20_STATUS_BUSY) == 0)
        {
          break;
        }

      delay(AHT20_POLL_DELAY_MS);
    }

  if ((d[0] & AHT20_STATUS_BUSY) != 0)
    {
      return AHT20_ERR_BUSY;
    }

  raw_h = ((uint32_t)d[1] << 12) |
          ((uint32_t)d[2] << 4) |
          ((uint32_t)d[3] >> 4);

  raw_t = ((uint32_t)(d[3] & 0x0F) << 16) |
          ((uint32_t)d[4] << 8) |
          (uint32_t)d[5];

  sample->hum_x100 = (raw_h * 625u + 32768u) >> 16;
  sample->temp_c_x100 = (int32_t)((raw_t * 625u) >> 15) - 5000;

  return AHT20_OK;
}
