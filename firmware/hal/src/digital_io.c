/****************************************************************************
 * hal/src/digital_io.c
 *
 *   Implementacao da entrada e saida digital da HAL. Repassa cada chamada ao
 *   BSP, que sabe em qual porta e pino esta cada indice da placa.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "digital_io.h"
#include "bsp_gpio.h"
#include "stm32_gpio.h"

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: digitalWrite
 ****************************************************************************/

void digitalWrite(uint8_t pin, uint8_t value)
{
  bsp_gpio_write(pin, value);
}

/****************************************************************************
 * Name: digitalRead
 ****************************************************************************/

uint8_t digitalRead(uint8_t pin)
{
  return bsp_gpio_read(pin);
}

/****************************************************************************
 * Name: pinMode
 ****************************************************************************/

void pinMode(uint8_t pin, uint8_t mode)
{
  switch (mode)
    {
      case INPUT:
        bsp_gpio_config(pin, STM32_GPIO_INPUT, STM32_GPIO_NOPULL);
        break;

      case OUTPUT:
        bsp_gpio_config(pin, STM32_GPIO_OUTPUT, STM32_GPIO_NOPULL);
        break;

      case INPUT_PULLUP:
        bsp_gpio_config(pin, STM32_GPIO_INPUT, STM32_GPIO_PULLUP);
        break;

      default:
        return;
    }
}