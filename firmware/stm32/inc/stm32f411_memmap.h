
#ifndef __STM32_INC_STM32F411_MEMMAP_H
#define __STM32_INC_STM32F411_MEMMAP_H

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Enderecos base conferidos no RM0383, secao 2.3 (Memory map). */

#define STM32_I2C1_BASE   0x40005400  /* APB1 */
#define STM32_SYSCFG_BASE 0x40013800  /* APB2 */
#define STM32_GPIOA_BASE  0x40020000
#define STM32_GPIOB_BASE  0x40020400
#define STM32_GPIOC_BASE  0x40020800
#define STM32_RCC_BASE    0x40023800

#endif /* __STM32_INC_STM32F411_MEMMAP_H */
