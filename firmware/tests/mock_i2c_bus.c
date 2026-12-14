/****************************************************************************
 * tests/mock_i2c_bus.c
 *
 *   Implementacao do barramento I2C falso (ver mock_i2c_bus.h). Cada
 *   dispositivo e um vetor de 256 "registradores": uma escrita com
 *   len >= 2 grava buf[1..] a partir do registrador buf[0], como num
 *   dispositivo real, e i2c_bus_read_reg() le dali.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stddef.h>
#include <string.h>

#include "mock_i2c_bus.h"

/****************************************************************************
 * Private Types
 ****************************************************************************/

struct mock_i2c_device
{
  uint8_t used;
  uint8_t addr;
  uint8_t regs[256];
};

/****************************************************************************
 * Private Data
 ****************************************************************************/

static struct mock_i2c_device g_mock_devices[MOCK_I2C_MAX_DEVICES];

static uint8_t g_mock_log[MOCK_I2C_LOG_SIZE];
static uint32_t g_mock_log_len;

static uint32_t g_mock_write_count;
static uint32_t g_mock_read_count;
static uint8_t g_mock_last_addr;
static int g_mock_fail_next;

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static struct mock_i2c_device *mock_find(uint8_t addr)
{
  int i;

  for (i = 0; i < MOCK_I2C_MAX_DEVICES; i++)
    {
      if (g_mock_devices[i].used && g_mock_devices[i].addr == addr)
        {
          return &g_mock_devices[i];
        }
    }

  return NULL;
}

/* Erro programado? Devolve e consome o erro. */

static int mock_take_fail(void)
{
  int err = g_mock_fail_next;

  g_mock_fail_next = I2C_BUS_OK;
  return err;
}

/****************************************************************************
 * Public Functions: controle do mock
 ****************************************************************************/

void mock_i2c_bus_reset(void)
{
  memset(g_mock_devices, 0, sizeof(g_mock_devices));
  g_mock_log_len = 0;
  g_mock_write_count = 0;
  g_mock_read_count = 0;
  g_mock_last_addr = 0;
  g_mock_fail_next = I2C_BUS_OK;
}

int mock_i2c_bus_add_device(uint8_t addr)
{
  int i;

  if (mock_find(addr) != NULL)
    {
      return 0;
    }

  for (i = 0; i < MOCK_I2C_MAX_DEVICES; i++)
    {
      if (!g_mock_devices[i].used)
        {
          g_mock_devices[i].used = 1;
          g_mock_devices[i].addr = addr;
          return 0;
        }
    }

  return -1;
}

void mock_i2c_bus_set_regs(uint8_t addr, uint8_t reg,
                           const uint8_t *data, uint32_t len)
{
  struct mock_i2c_device *dev = mock_find(addr);
  uint32_t i;

  if (dev == NULL)
    {
      return;
    }

  for (i = 0; i < len; i++)
    {
      dev->regs[(uint8_t)(reg + i)] = data[i];
    }
}

uint8_t mock_i2c_bus_get_reg(uint8_t addr, uint8_t reg)
{
  struct mock_i2c_device *dev = mock_find(addr);

  return dev != NULL ? dev->regs[reg] : 0;
}

void mock_i2c_bus_fail_next(int err)
{
  g_mock_fail_next = err;
}

const uint8_t *mock_i2c_bus_log(void)
{
  return g_mock_log;
}

uint32_t mock_i2c_bus_log_len(void)
{
  return g_mock_log_len;
}

void mock_i2c_bus_log_clear(void)
{
  g_mock_log_len = 0;
}

uint32_t mock_i2c_bus_write_count(void)
{
  return g_mock_write_count;
}

uint32_t mock_i2c_bus_read_count(void)
{
  return g_mock_read_count;
}

uint8_t mock_i2c_bus_last_addr(void)
{
  return g_mock_last_addr;
}

/****************************************************************************
 * Public Functions: interface i2c_bus.h
 ****************************************************************************/

int i2c_bus_init(void)
{
  return I2C_BUS_OK;
}

int i2c_bus_write(uint8_t addr, const uint8_t *buf, uint32_t len)
{
  struct mock_i2c_device *dev;
  uint32_t i;
  int err;

  if (addr > 0x7F || (len > 0 && buf == NULL))
    {
      return I2C_BUS_ERR_PARAM;
    }

  g_mock_write_count++;
  g_mock_last_addr = addr;

  err = mock_take_fail();
  if (err != I2C_BUS_OK)
    {
      return err;
    }

  dev = mock_find(addr);
  if (dev == NULL)
    {
      return I2C_BUS_ERR_NACK;
    }

  for (i = 0; i < len && g_mock_log_len < MOCK_I2C_LOG_SIZE; i++)
    {
      g_mock_log[g_mock_log_len++] = buf[i];
    }

  for (i = 1; i < len; i++)
    {
      dev->regs[(uint8_t)(buf[0] + i - 1)] = buf[i];
    }

  return I2C_BUS_OK;
}

int i2c_bus_read_reg(uint8_t addr, uint8_t reg, uint8_t *buf, uint32_t len)
{
  struct mock_i2c_device *dev;
  uint32_t i;
  int err;

  if (addr > 0x7F || buf == NULL || len == 0)
    {
      return I2C_BUS_ERR_PARAM;
    }

  g_mock_read_count++;
  g_mock_last_addr = addr;

  err = mock_take_fail();
  if (err != I2C_BUS_OK)
    {
      return err;
    }

  dev = mock_find(addr);
  if (dev == NULL)
    {
      return I2C_BUS_ERR_NACK;
    }

  for (i = 0; i < len; i++)
    {
      buf[i] = dev->regs[(uint8_t)(reg + i)];
    }

  return I2C_BUS_OK;
}

int i2c_bus_read(uint8_t addr, uint8_t *buf, uint32_t len)
{
  struct mock_i2c_device *dev;
  uint32_t i;
  int err;

  if (addr > 0x7F || buf == NULL || len == 0)
    {
      return I2C_BUS_ERR_PARAM;
    }

  g_mock_read_count++;
  g_mock_last_addr = addr;

  err = mock_take_fail();
  if (err != I2C_BUS_OK)
    {
      return err;
    }

  dev = mock_find(addr);
  if (dev == NULL)
    {
      return I2C_BUS_ERR_NACK;
    }

  for (i = 0; i < len; i++)
    {
      buf[i] = dev->regs[i];
    }

  return I2C_BUS_OK;
}
