
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "armv7m.h"

/****************************************************************************
 * Private Data
 ****************************************************************************/

static uint32_t g_reg;
static uint32_t g_addr_calls;
static uint32_t g_value_calls;

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static uintptr_t test_addr(void)
{
  g_addr_calls++;
  return (uintptr_t)&g_reg;
}

static uint32_t test_value(void)
{
  g_value_calls++;
  return 0x12345678U;
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int main(void)
{
  g_reg = 0;

  putreg32(0xA5A5A5A5U, &g_reg);
  assert(getreg32(&g_reg) == 0xA5A5A5A5U);

  modifyreg32((uintptr_t)&g_reg, 0x0000000FU, 0x0000000AU);
  assert(g_reg == 0xA5A5A5AAU);

  g_addr_calls = 0;
  g_value_calls = 0;

  putreg32(test_value(), test_addr());

  assert(g_addr_calls == 1);
  assert(g_value_calls == 1);
  assert(g_reg == 0x12345678U);

  g_reg = 0xFFFFFFFFU;
  modifyreg32((uintptr_t)&g_reg, 0x0000000FU, 0x00000005U);
  assert(g_reg == 0xFFFFFFF5U);

  printf("test_regops: OK\n");

  return 0;
}
