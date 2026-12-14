/****************************************************************************
 * stm32/inc/stm32_i2c.h
 *
 *   Driver do I2C1 do STM32F411 como mestre, no modo padrao (100 kHz), por
 *   polling. Toda espera tem limite de tempo medido com o SysTick
 *   (armv7m_systick_gettick), entao nenhuma funcao fica presa em laco
 *   infinito se o escravo sumir ou o barramento travar. Por isso o SysTick
 *   precisa estar ligado (init()) antes de usar este driver.
 *
 *   Os pinos nao sao configurados aqui: quem conhece a placa (hal/i2c_bus)
 *   coloca SCL e SDA em AF4, open-drain, e informa o clock da APB1.
 *
 ****************************************************************************/

#ifndef __STM32_INC_STM32_I2C_H
#define __STM32_INC_STM32_I2C_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Codigos de retorno */

#define STM32_I2C_OK            0
#define STM32_I2C_ERR_NACK     -1   /* escravo nao respondeu (AF) */
#define STM32_I2C_ERR_TIMEOUT  -2   /* flag esperado nao chegou no prazo */
#define STM32_I2C_ERR_BUS      -3   /* erro de barramento, arbitragem ou
                                     * barramento preso em nivel baixo */
#define STM32_I2C_ERR_PARAM    -4   /* argumento invalido */

/* Velocidade do SCL e prazo maximo de cada espera */

#define STM32_I2C_SPEED_HZ      100000U
#define STM32_I2C_TIMEOUT_MS    10U

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/****************************************************************************
 * Name: stm32_i2c1_init
 *
 * Description:
 *   Liga o clock do I2C1, reseta o periferico e o configura como mestre a
 *   100 kHz no modo padrao: CR2.FREQ = PCLK1 em MHz,
 *   CCR = PCLK1 / (2 * 100 kHz) e TRISE = FREQ + 1. Por fim liga o PE.
 *
 * Input Parameters:
 *   pclk1_hz - clock da APB1 em Hz (BOARD_PCLK1_HZ); de 2 MHz a 50 MHz
 *
 * Returned Value:
 *   STM32_I2C_OK ou STM32_I2C_ERR_PARAM (clock fora da faixa; nada e
 *   alterado).
 *
 ****************************************************************************/

int stm32_i2c1_init(uint32_t pclk1_hz);

/****************************************************************************
 * Name: stm32_i2c1_write
 *
 * Description:
 *   Transacao de escrita completa: START, endereco + W, len bytes, STOP.
 *   Com len = 0 so envia o endereco, o que serve para testar se um
 *   dispositivo responde naquele endereco.
 *
 * Input Parameters:
 *   addr - endereco de 7 bits do escravo (ex.: 0x3C)
 *   buf  - bytes a enviar (pode ser NULL se len = 0)
 *   len  - quantidade de bytes
 *
 * Returned Value:
 *   STM32_I2C_OK, STM32_I2C_ERR_NACK, STM32_I2C_ERR_TIMEOUT,
 *   STM32_I2C_ERR_BUS ou STM32_I2C_ERR_PARAM.
 *
 ****************************************************************************/

int stm32_i2c1_write(uint8_t addr, const uint8_t *buf, uint32_t len);

/****************************************************************************
 * Name: stm32_i2c1_write_read
 *
 * Description:
 *   Le registradores de um dispositivo: START, endereco + W, reg, START
 *   repetido, endereco + R, len bytes (o ultimo com NACK), STOP. Segue o
 *   procedimento do RM0383 (secao 18.3.3) para 1, 2 e mais de 2 bytes.
 *
 * Input Parameters:
 *   addr - endereco de 7 bits do escravo (ex.: 0x76)
 *   reg  - registrador inicial a ler (ex.: 0xD0, chip ID do BME280)
 *   buf  - destino dos bytes lidos
 *   len  - quantidade de bytes, pelo menos 1
 *
 * Returned Value:
 *   STM32_I2C_OK, STM32_I2C_ERR_NACK, STM32_I2C_ERR_TIMEOUT,
 *   STM32_I2C_ERR_BUS ou STM32_I2C_ERR_PARAM.
 *
 ****************************************************************************/

int stm32_i2c1_write_read(uint8_t addr, uint8_t reg,
                          uint8_t *buf, uint32_t len);

/****************************************************************************
 * Name: stm32_i2c1_recover
 *
 * Description:
 *   Destrava o barramento quando um escravo ficou segurando SDA em nivel
 *   baixo (por exemplo, a placa resetou no meio de uma leitura). Desliga o
 *   I2C1, assume SCL e SDA como GPIO e gera ate 9 pulsos de clock ate o
 *   escravo soltar SDA, seguidos de uma condicao de STOP. As linhas nunca
 *   sao levadas a nivel alto pelo STM32: "soltar" e virar entrada com
 *   pull-up, como num open-drain.
 *
 *   Ao terminar os pinos ficam como entrada com pull-up: o chamador deve
 *   devolve-los ao modo alternativo e chamar stm32_i2c1_init() de novo.
 *
 * Input Parameters:
 *   scl_port, scl_pin - porta (0 = A, 1 = B, 2 = C) e pino do SCL
 *   sda_port, sda_pin - porta e pino do SDA
 *
 * Returned Value:
 *   STM32_I2C_OK se as duas linhas terminaram em nivel alto,
 *   STM32_I2C_ERR_BUS caso contrario.
 *
 ****************************************************************************/

int stm32_i2c1_recover(uint8_t scl_port, uint8_t scl_pin,
                       uint8_t sda_port, uint8_t sda_pin);

/****************************************************************************
 * Name: stm32_i2c1_read
 *
 * Description:
 *   Leitura simples (sem escrever registrador antes): START, endereco + R,
 *   len bytes (o ultimo com NACK), STOP. Usada por dispositivos baseados em
 *   comandos (como o AHT20), em que nao ha registrador: o dispositivo
 *   devolve os dados a partir do estado em que esta.
 *
 * Input Parameters:
 *   addr - endereco de 7 bits do escravo (ex.: 0x38)
 *   buf  - destino dos bytes lidos
 *   len  - quantidade de bytes, pelo menos 1
 *
 * Returned Value:
 *   STM32_I2C_OK, STM32_I2C_ERR_NACK, STM32_I2C_ERR_TIMEOUT,
 *   STM32_I2C_ERR_BUS ou STM32_I2C_ERR_PARAM.
 *
 ****************************************************************************/

int stm32_i2c1_read(uint8_t addr, uint8_t *buf, uint32_t len);

#endif /* __STM32_INC_STM32_I2C_H */
