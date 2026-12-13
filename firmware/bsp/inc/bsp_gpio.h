#ifndef __BSP_INC_BSP_GPIO_H
#define __BSP_INC_BSP_GPIO_H

#include <stdint.h>

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

void bsp_gpio_config(uint8_t pin, uint8_t mode, uint8_t pull);
uint8_t bsp_gpio_read(uint8_t pin);
void bsp_gpio_write(uint8_t pin, uint8_t value);

#endif /* __BSP_INC_BSP_GPIO_H */
