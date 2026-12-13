#ifndef __STM32_INC_STM32_GPIO_H
#define __STM32_INC_STM32_GPIO_H

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define STM32_GPIO_INPUT       0
#define STM32_GPIO_OUTPUT      1

#define STM32_GPIO_NOPULL      0
#define STM32_GPIO_PULLUP      1
#define STM32_GPIO_PULLDOWN    2

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

void stm32_gpio_config(uint8_t port, uint8_t pin,
                       uint8_t mode, uint8_t pull);

uint8_t stm32_gpio_read(uint8_t port, uint8_t pin);

void stm32_gpio_write(uint8_t port, uint8_t pin, uint8_t value);

#endif /* __STM32_INC_STM32_GPIO_H */
