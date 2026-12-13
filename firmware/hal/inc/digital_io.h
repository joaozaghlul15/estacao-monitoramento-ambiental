/****************************************************************************
 * hal/inc/digital_io.h
 *
 *   Interface de entrada e saida digital da HAL, no estilo Arduino. E a
 *   unica API que a aplicacao usa para ler e escrever pinos: ela nao conhece
 *   portas, registradores nem a pinagem fisica da placa.
 *
 ****************************************************************************/

#ifndef __HAL_INC_DIGITAL_IO_H
#define __HAL_INC_DIGITAL_IO_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/****************************************************************************
 * Public Types
 ****************************************************************************/

/* Nivel logico de um pino. */

enum digital_io_state_e
{
  LOW = 0,
  HIGH
};

/* Modo de operacao de um pino. INPUT_PULLUP liga o resistor de pull-up
 * interno do STM32: a entrada le HIGH em repouso e LOW quando o botao liga o
 * pino ao GND (e o caso dos botoes PB0 e PB1 do projeto). */

enum digital_io_mode_e
{
  INPUT,
  OUTPUT,
  INPUT_PULLUP
};

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/****************************************************************************
 * Name: pinMode
 *
 * Description:
 *   Configura um pino da placa como entrada, saida ou entrada com pull-up.
 *
 * Input Parameters:
 *   pin  - indice do pino na placa (BOARD_PIN_*, definido em board.h)
 *   mode - INPUT, OUTPUT ou INPUT_PULLUP
 *
 * Returned Value:
 *   Nenhum.
 *
 ****************************************************************************/

void pinMode(uint8_t pin, uint8_t mode);

/****************************************************************************
 * Name: digitalWrite
 *
 * Description:
 *   Escreve o nivel HIGH ou LOW em um pino configurado como saida.
 *
 * Input Parameters:
 *   pin   - indice do pino na placa (BOARD_PIN_*)
 *   value - HIGH ou LOW
 *
 * Returned Value:
 *   Nenhum.
 *
 ****************************************************************************/

void digitalWrite(uint8_t pin, uint8_t value);

/****************************************************************************
 * Name: digitalRead
 *
 * Description:
 *   Le o nivel logico presente em um pino.
 *
 * Input Parameters:
 *   pin - indice do pino na placa (BOARD_PIN_*)
 *
 * Returned Value:
 *   HIGH ou LOW.
 *
 ****************************************************************************/

uint8_t digitalRead(uint8_t pin);

#endif /* __HAL_INC_DIGITAL_IO_H */