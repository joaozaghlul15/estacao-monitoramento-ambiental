/****************************************************************************
 * stm32/inc/stm32f411_i2c.h
 *
 *   Registradores do periferico I2C do STM32F411 (RM0383, secao 18.6).
 *   Somente #define: offsets em relacao a STM32_I2Cx_BASE e bits de cada
 *   registrador que o driver stm32_i2c usa.
 *
 ****************************************************************************/

#ifndef __STM32_INC_STM32F411_I2C_H
#define __STM32_INC_STM32F411_I2C_H

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Offsets dos registradores */

#define STM32_I2C_CR1          0x00
#define STM32_I2C_CR2          0x04
#define STM32_I2C_OAR1         0x08
#define STM32_I2C_OAR2         0x0C
#define STM32_I2C_DR           0x10
#define STM32_I2C_SR1          0x14
#define STM32_I2C_SR2          0x18
#define STM32_I2C_CCR          0x1C
#define STM32_I2C_TRISE        0x20
#define STM32_I2C_FLTR         0x24

/* CR1 */

#define I2C_CR1_PE             (1U << 0)   /* liga o periferico */
#define I2C_CR1_START          (1U << 8)   /* gera START (ou START repetido) */
#define I2C_CR1_STOP           (1U << 9)   /* gera STOP depois do byte atual */
#define I2C_CR1_ACK            (1U << 10)  /* responde ACK ao receber */
#define I2C_CR1_POS            (1U << 11)  /* ACK vale para o proximo byte */
#define I2C_CR1_SWRST          (1U << 15)  /* reset por software */

/* CR2: frequencia do clock da APB1 em MHz (2 a 50) */

#define I2C_CR2_FREQ_SHIFT     0
#define I2C_CR2_FREQ_MASK      (0x3FU << I2C_CR2_FREQ_SHIFT)

/* OAR1: o bit 14 deve ser mantido em 1 pelo software (RM0383) */

#define I2C_OAR1_BIT14         (1U << 14)

/* SR1 */

#define I2C_SR1_SB             (1U << 0)   /* START enviado */
#define I2C_SR1_ADDR           (1U << 1)   /* endereco enviado e reconhecido */
#define I2C_SR1_BTF            (1U << 2)   /* transferencia de byte concluida */
#define I2C_SR1_RXNE           (1U << 6)   /* DR tem um byte recebido */
#define I2C_SR1_TXE            (1U << 7)   /* DR vazio na transmissao */
#define I2C_SR1_BERR           (1U << 8)   /* erro de barramento */
#define I2C_SR1_ARLO           (1U << 9)   /* perda de arbitragem */
#define I2C_SR1_AF             (1U << 10)  /* falha de ACK (NACK) */
#define I2C_SR1_OVR            (1U << 11)
#define I2C_SR1_TIMEOUT        (1U << 14)

#define I2C_SR1_ERRORS         (I2C_SR1_BERR | I2C_SR1_ARLO | I2C_SR1_AF | \
                                I2C_SR1_OVR | I2C_SR1_TIMEOUT)

/* SR2 */

#define I2C_SR2_MSL            (1U << 0)   /* modo mestre */
#define I2C_SR2_BUSY           (1U << 1)   /* barramento ocupado */

/* CCR: modo padrao (Sm, F/S = 0, ate 100 kHz) com
 * T_alto = T_baixo = CCR * T_pclk1, logo CCR = PCLK1 / (2 * f_scl). */

#define I2C_CCR_CCR_MASK       0x0FFFU
#define I2C_CCR_DUTY           (1U << 14)
#define I2C_CCR_FS             (1U << 15)

/* TRISE: no modo padrao vale FREQ + 1 (subida maxima de 1000 ns) */

#define I2C_TRISE_MASK         0x3FU

#endif /* __STM32_INC_STM32F411_I2C_H */
