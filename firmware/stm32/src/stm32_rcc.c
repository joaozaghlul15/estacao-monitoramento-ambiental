#include "stm32_rcc.h"
#include "stm32f411_memmap.h"
#include "stm32f411_rcc.h"
#include "armv7m.h"

void stm32_rcc_enable_gpio(uint8_t port)
{
  if (port > 2)
    {
      return;
    }

  modifyreg32(STM32_RCC_BASE + STM32_RCC_AHB1ENR,
              0,
              (1U << port));

  (void)getreg32(STM32_RCC_BASE + STM32_RCC_AHB1ENR);
}

