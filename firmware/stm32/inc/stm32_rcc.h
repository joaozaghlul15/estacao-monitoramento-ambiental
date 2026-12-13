#ifndef __STM32_INC_STM32_RCC_H
#define __STM32_INC_STM32_RCC_H

#include <stdint.h>

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

void stm32_rcc_enable_gpio(uint8_t port);

/****************************************************************************
 * Name: stm32_rcc_enable_i2c1
 *
 * Description:
 *   Liga o clock do I2C1 (APB1ENR.I2C1EN) e le o registrador de volta para
 *   garantir que o clock ja chegou ao periferico antes do primeiro acesso.
 *
 * Returned Value:
 *   Nenhum.
 *
 ****************************************************************************/

void stm32_rcc_enable_i2c1(void);

/****************************************************************************
 * Name: stm32_rcc_reset_i2c1
 *
 * Description:
 *   Pulsa o reset do I2C1 (APB1RSTR.I2C1RST): todos os registradores do
 *   periferico voltam ao valor de reset. Usado antes de (re)configurar.
 *
 * Returned Value:
 *   Nenhum.
 *
 ****************************************************************************/

void stm32_rcc_reset_i2c1(void);

/****************************************************************************
 * Name: stm32_rcc_enable_syscfg
 *
 * Description:
 *   Liga o clock do SYSCFG (APB2ENR.SYSCFGEN), necessario para escrever em
 *   SYSCFG_EXTICR ao ligar pinos as linhas de EXTI.
 *
 * Returned Value:
 *   Nenhum.
 *
 ****************************************************************************/

void stm32_rcc_enable_syscfg(void);

#endif /* __STM32_INC_STM32_RCC_H */
