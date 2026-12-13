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

#define STM32_GPIO_PUSHPULL    0
#define STM32_GPIO_OPENDRAIN   1

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

void stm32_gpio_config(uint8_t port, uint8_t pin,
                       uint8_t mode, uint8_t pull);

uint8_t stm32_gpio_read(uint8_t port, uint8_t pin);

void stm32_gpio_write(uint8_t port, uint8_t pin, uint8_t value);

/****************************************************************************
 * Name: stm32_gpio_config_af
 *
 * Description:
 *   Entrega o pino a um periferico (modo alternativo). Escreve a funcao
 *   alternativa em AFRL/AFRH antes de mudar o MODER, para o pino nunca
 *   ficar ligado ao periferico errado. Usado pelo I2C1 em PB6/PB7 com AF4,
 *   open-drain e pull-up.
 *
 * Input Parameters:
 *   port  - 0 = GPIOA, 1 = GPIOB, 2 = GPIOC
 *   pin   - 0 a 15
 *   af    - funcao alternativa, 0 a 15 (ex.: GPIO_AF4_I2C)
 *   otype - STM32_GPIO_PUSHPULL ou STM32_GPIO_OPENDRAIN
 *   pull  - STM32_GPIO_NOPULL, STM32_GPIO_PULLUP ou STM32_GPIO_PULLDOWN
 *
 * Returned Value:
 *   Nenhum. Parametros invalidos sao ignorados (nada e alterado).
 *
 ****************************************************************************/

void stm32_gpio_config_af(uint8_t port, uint8_t pin, uint8_t af,
                          uint8_t otype, uint8_t pull);

#endif /* __STM32_INC_STM32_GPIO_H */
