#ifndef __BSP_INC_BOARD_H
#define __BSP_INC_BOARD_H

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define BOARD_SYSCLK_HZ       16000000U

/* Clock da APB1, onde fica o I2C1. Com o HSI de 16 MHz e os prescalers no
 * valor de reset (AHB e APB1 divididos por 1), PCLK1 = SYSCLK. */

#define BOARD_PCLK1_HZ        BOARD_SYSCLK_HZ

#define BOARD_LED_ON          1
#define BOARD_LED_OFF         0

/* O LED da placa (PC13) acende com nivel baixo. */

#define BOARD_LED_BUILTIN_ON  0
#define BOARD_LED_BUILTIN_OFF 1

#define BOARD_PIN_LED_BUILTIN 0
#define BOARD_PIN_LED_GREEN   1
#define BOARD_PIN_LED_RED     2
#define BOARD_PIN_LED_YELLOW  3

#define BOARD_PIN_BUTTON_1    4
#define BOARD_PIN_BUTTON_2    5
#define BOARD_PIN_BUZZER      6

/* I2C1: SCL em PB6 e SDA em PB7, funcao alternativa AF4, open-drain com
 * pull-up. Nao passam por pinMap: quem os configura e o hal/i2c_bus. */

#define BOARD_I2C1_SCL_PORT   1  /* GPIOB */
#define BOARD_I2C1_SCL_PIN    6
#define BOARD_I2C1_SDA_PORT   1  /* GPIOB */
#define BOARD_I2C1_SDA_PIN    7
#define BOARD_I2C1_AF         4

/* Enderecos I2C (7 bits) dos dispositivos. O BME280 responde em 0x76 com
 * SDO em GND ou em 0x77 com SDO em VCC; o driver testa os dois. */

#define BOARD_I2C_ADDR_BME280     0x76
#define BOARD_I2C_ADDR_BME280_ALT 0x77
#define BOARD_I2C_ADDR_SSD1306    0x3C

#endif /* __BSP_INC_BOARD_H */
