
#ifndef __STM32_INC_STM32F411_RCC_H
#define __STM32_INC_STM32F411_RCC_H

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Offsets dos registradores (RM0383, secao 6.3) */

#define STM32_RCC_APB1RSTR      0x20
#define STM32_RCC_AHB1ENR       0x30
#define STM32_RCC_APB1ENR       0x40
#define STM32_RCC_APB2ENR       0x44

/* AHB1ENR: clock das portas GPIO */

#define RCC_AHB1ENR_GPIOAEN     (1U << 0)
#define RCC_AHB1ENR_GPIOBEN     (1U << 1)
#define RCC_AHB1ENR_GPIOCEN     (1U << 2)

/* APB1RSTR e APB1ENR: reset e clock do I2C1 (mesmo bit nos dois) */

#define RCC_APB1RSTR_I2C1RST    (1U << 21)
#define RCC_APB1ENR_I2C1EN      (1U << 21)

/* APB2ENR: clock do SYSCFG (necessario para ligar pinos ao EXTI) */

#define RCC_APB2ENR_SYSCFGEN    (1U << 14)

#endif /* __STM32_INC_STM32F411_RCC_H */
