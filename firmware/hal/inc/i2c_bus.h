/****************************************************************************
 * hal/inc/i2c_bus.h
 *
 *   Barramento I2C abstrato da HAL. Os drivers de dispositivo (BME280,
 *   SSD1306) so conhecem esta interface: nao sabem qual periferico, quais
 *   pinos nem qual chip estao por baixo. Na placa ela e implementada por
 *   hal/src/i2c_bus.c sobre o stm32_i2c; nos testes do PC, por
 *   tests/mock_i2c_bus.c.
 *
 ****************************************************************************/

#ifndef __HAL_INC_I2C_BUS_H
#define __HAL_INC_I2C_BUS_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Codigos de retorno (negativos = erro) */

#define I2C_BUS_OK             0
#define I2C_BUS_ERR_NACK      -1   /* dispositivo nao respondeu */
#define I2C_BUS_ERR_TIMEOUT   -2   /* transacao nao terminou no prazo */
#define I2C_BUS_ERR_BUS       -3   /* barramento travado ou com erro */
#define I2C_BUS_ERR_PARAM     -4   /* argumento invalido */

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/****************************************************************************
 * Name: i2c_bus_init
 *
 * Description:
 *   Prepara o barramento: destrava as linhas se algum dispositivo ficou
 *   segurando SDA, coloca SCL e SDA no modo alternativo (open-drain,
 *   pull-up) e configura o periferico a 100 kHz. Deve ser chamada depois
 *   de init() (as esperas usam o SysTick) e antes de qualquer transacao.
 *
 * Returned Value:
 *   I2C_BUS_OK ou um codigo de erro I2C_BUS_ERR_*.
 *
 ****************************************************************************/

int i2c_bus_init(void);

/****************************************************************************
 * Name: i2c_bus_write
 *
 * Description:
 *   Envia len bytes para o dispositivo em uma unica transacao. Para
 *   escrever um registrador, buf[0] e o numero do registrador e os bytes
 *   seguintes sao os dados. Com len = 0 so testa se o endereco responde.
 *
 * Input Parameters:
 *   addr - endereco de 7 bits do dispositivo
 *   buf  - bytes a enviar (pode ser NULL se len = 0)
 *   len  - quantidade de bytes
 *
 * Returned Value:
 *   I2C_BUS_OK ou um codigo de erro I2C_BUS_ERR_*.
 *
 ****************************************************************************/

int i2c_bus_write(uint8_t addr, const uint8_t *buf, uint32_t len);

/****************************************************************************
 * Name: i2c_bus_read_reg
 *
 * Description:
 *   Le len bytes a partir do registrador reg do dispositivo (escreve reg e
 *   le com START repetido).
 *
 * Input Parameters:
 *   addr - endereco de 7 bits do dispositivo
 *   reg  - primeiro registrador a ler
 *   buf  - destino dos bytes
 *   len  - quantidade de bytes, pelo menos 1
 *
 * Returned Value:
 *   I2C_BUS_OK ou um codigo de erro I2C_BUS_ERR_*.
 *
 ****************************************************************************/

int i2c_bus_read_reg(uint8_t addr, uint8_t reg, uint8_t *buf, uint32_t len);

/****************************************************************************
 * Name: i2c_bus_read
 *
 * Description:
 *   Leitura simples, sem registro: START + endereco + R e le len bytes
 *   (o ultimo com NACK). Usada por dispositivos baseados em comandos
 *   (como o AHT20), em que nao ha registrador: os dados sao lidos a
 *   partir do estado em que o dispositivo esta.
 *
 * Input Parameters:
 *   addr - endereco de 7 bits do dispositivo
 *   buf  - destino dos bytes
 *   len  - quantidade de bytes, pelo menos 1
 *
 * Returned Value:
 *   I2C_BUS_OK ou um codigo de erro I2C_BUS_ERR_*.
 *
 ****************************************************************************/

int i2c_bus_read(uint8_t addr, uint8_t *buf, uint32_t len);

#endif /* __HAL_INC_I2C_BUS_H */
