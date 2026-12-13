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


void stm32_rcc_enable_i2c1(void)
{
  modifyreg32(STM32_RCC_BASE + STM32_RCC_APB1ENR,
              0,
              RCC_APB1ENR_I2C1EN);

  (void)getreg32(STM32_RCC_BASE + STM32_RCC_APB1ENR);
}

void stm32_rcc_reset_i2c1(void)
{
  modifyreg32(STM32_RCC_BASE + STM32_RCC_APB1RSTR,
              0,
              RCC_APB1RSTR_I2C1RST);

  modifyreg32(STM32_RCC_BASE + STM32_RCC_APB1RSTR,
              RCC_APB1RSTR_I2C1RST,
              0);
}

void stm32_rcc_enable_syscfg(void)
{
  modifyreg32(STM32_RCC_BASE + STM32_RCC_APB2ENR,
              0,
              RCC_APB2ENR_SYSCFGEN);

  (void)getreg32(STM32_RCC_BASE + STM32_RCC_APB2ENR);
}
