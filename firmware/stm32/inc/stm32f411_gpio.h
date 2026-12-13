
#ifndef __STM32_INC_STM32F411_GPIO_H
#define __STM32_INC_STM32F411_GPIO_H

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Offsets dos registradores (RM0383, secao 8.4) */

#define STM32_GPIO_MODER       0x00
#define STM32_GPIO_OTYPER      0x04
#define STM32_GPIO_OSPEEDR     0x08
#define STM32_GPIO_PUPDR       0x0C
#define STM32_GPIO_IDR         0x10
#define STM32_GPIO_ODR         0x14
#define STM32_GPIO_BSRR        0x18
#define STM32_GPIO_AFRL        0x20
#define STM32_GPIO_AFRH        0x24

/* MODER: 2 bits por pino */

#define GPIO_MODER_SHIFT(p)    ((p) * 2U)
#define GPIO_MODER_MASK(p)     (3U << GPIO_MODER_SHIFT(p))
#define GPIO_MODER_INPUT       0U
#define GPIO_MODER_OUTPUT      1U
#define GPIO_MODER_ALTFN       2U
#define GPIO_MODER_ANALOG      3U

/* OTYPER: 1 bit por pino (0 = push-pull, 1 = open-drain) */

#define GPIO_OTYPER_OD(p)      (1U << (p))

/* AFRL (pinos 0 a 7) e AFRH (pinos 8 a 15): 4 bits por pino. O pino p usa
 * o campo (p % 8) do registrador escolhido. */

#define GPIO_AFR_REG(p)        ((p) < 8U ? STM32_GPIO_AFRL : STM32_GPIO_AFRH)
#define GPIO_AFR_SHIFT(p)      (((p) & 7U) * 4U)
#define GPIO_AFR_MASK(p)       (0xFU << GPIO_AFR_SHIFT(p))

/* Funcoes alternativas usadas no projeto (RM0383 / datasheet, tabela 9) */

#define GPIO_AF4_I2C           4U

#endif /* __STM32_INC_STM32F411_GPIO_H */
