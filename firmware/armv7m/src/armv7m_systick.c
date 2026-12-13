
/****************************************************************************
 * armv7m/src/armv7m_systick.c
 *
 * Implementacao do driver SysTick do nucleo Cortex-M4.
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "armv7m_systick.h"
#include "armv7m_nvic.h"
#include "armv7m.h"

/****************************************************************************
 * Private Data
 ****************************************************************************/

static volatile uint32_t g_ticks;


int armv7m_systick_init(uint32_t reload)
{
  if (reload < 2U || reload > 16777216U)
    {
      return -1;
    }

  g_ticks = 0U;

  putreg32(reload - 1U, ARMV7M_SYSTICK_LOAD);
  putreg32(0U, ARMV7M_SYSTICK_VAL);

  putreg32(SYSTICK_CTRL_ENABLE |
           SYSTICK_CTRL_TICKINT |
           SYSTICK_CTRL_CLKSOURCE,
           ARMV7M_SYSTICK_CTRL);

  return 0;
}


void timenucleo_handler(void)
{
  g_ticks++;
}


uint32_t armv7m_systick_gettick(void)
{
  return g_ticks;
}
