/****************************************************************************
 * tests/mock_i2c_bus.h
 *
 *   Barramento I2C falso para os testes no PC. Implementa a mesma interface
 *   de hal/inc/i2c_bus.h, entao os drivers de dispositivo (BME280, SSD1306)
 *   sao ligados a ele sem mudar nada. O teste:
 *     - escolhe quais enderecos respondem (os outros dao NACK);
 *     - programa os bytes que cada dispositivo devolve na leitura;
 *     - confere tudo o que foi escrito no barramento;
 *     - pode forcar um erro na proxima transacao.
 *
 ****************************************************************************/

#ifndef __TESTS_MOCK_I2C_BUS_H
#define __TESTS_MOCK_I2C_BUS_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

#include "i2c_bus.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define MOCK_I2C_MAX_DEVICES   4
#define MOCK_I2C_LOG_SIZE      2048  /* cabe um framebuffer do SSD1306 */

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/* Volta ao estado inicial: nenhum dispositivo, log vazio, sem erro. */

void mock_i2c_bus_reset(void);

/* Faz o endereco responder (ACK). Devolve 0 ou -1 se nao couber. */

int mock_i2c_bus_add_device(uint8_t addr);

/* Programa len bytes do "registrador" reg em diante do dispositivo. */

void mock_i2c_bus_set_regs(uint8_t addr, uint8_t reg,
                           const uint8_t *data, uint32_t len);

/* Le um registrador do dispositivo (o que o driver escreveu nele). */

uint8_t mock_i2c_bus_get_reg(uint8_t addr, uint8_t reg);

/* A proxima transacao falha com o codigo err (I2C_BUS_ERR_*). */

void mock_i2c_bus_fail_next(int err);

/* Log de escrita: todos os bytes de todas as i2c_bus_write(), em ordem. */

const uint8_t *mock_i2c_bus_log(void);
uint32_t mock_i2c_bus_log_len(void);
void mock_i2c_bus_log_clear(void);

/* Contadores e ultimo endereco usado. */

uint32_t mock_i2c_bus_write_count(void);
uint32_t mock_i2c_bus_read_count(void);
uint8_t mock_i2c_bus_last_addr(void);

#endif /* __TESTS_MOCK_I2C_BUS_H */
