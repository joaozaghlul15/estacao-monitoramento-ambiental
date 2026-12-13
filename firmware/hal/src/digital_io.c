#include "digital_io.h"
#include "bsp_gpio.h"
#include "stm32_gpio.h"

void pinMode(uint8_t pin, uint8_t mode)
{
  bsp_gpio_config(pin, mode, STM32_GPIO_NOPULL);
}

void digitalWrite(uint8_t pin, uint8_t value)
{
  bsp_gpio_write(pin, value);
}

uint8_t digitalRead(uint8_t pin)
{
  return bsp_gpio_read(pin);
}
