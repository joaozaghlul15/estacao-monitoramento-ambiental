#include "stm32_gpio.h"
#include "stm32f411_memmap.h"
#include "stm32f411_gpio.h"
#include "stm32_rcc.h"
#include "armv7m.h"

static uintptr_t stm32_gpio_base(uint8_t port)
{
  switch (port)
    {
      case 0:
        return STM32_GPIOA_BASE;

      case 1:
        return STM32_GPIOB_BASE;

      case 2:
        return STM32_GPIOC_BASE;

      default:
        return 0;
    }
}

void stm32_gpio_config(uint8_t port, uint8_t pin,
                       uint8_t mode, uint8_t pull)
{
  uintptr_t base = stm32_gpio_base(port);

    if (base == 0 || pin > 15 ||
      mode > STM32_GPIO_OUTPUT || pull > STM32_GPIO_PULLDOWN)
    {
      return;
    }

  stm32_rcc_enable_gpio(port);

  modifyreg32(base + STM32_GPIO_MODER,
              3U << (pin * 2),
              (uint32_t)mode << (pin * 2));

  modifyreg32(base + STM32_GPIO_OTYPER,
              1U << pin,
              0);

  modifyreg32(base + STM32_GPIO_OSPEEDR,
              3U << (pin * 2),
              0);

  modifyreg32(base + STM32_GPIO_PUPDR,
              3U << (pin * 2),
              (uint32_t)pull << (pin * 2));
}

uint8_t stm32_gpio_read(uint8_t port, uint8_t pin)
{
  uintptr_t base = stm32_gpio_base(port);

  if (base == 0 || pin > 15)
    {
      return 0;
    }

  return (getreg32(base + STM32_GPIO_IDR) >> pin) & 1U;
}

void stm32_gpio_write(uint8_t port, uint8_t pin, uint8_t value)
{
  uintptr_t base = stm32_gpio_base(port);

  if (base == 0 || pin > 15)
    {
      return;
    }

  if (value)
    {
      putreg32(1U << pin, base + STM32_GPIO_BSRR);
    }
  else
    {
      putreg32(1U << (pin + 16), base + STM32_GPIO_BSRR);
    }
}
