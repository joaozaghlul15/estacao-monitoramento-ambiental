/****************************************************************************
 * app/src/app.c
 *
 * Implementacao da aplicacao da estacao de monitoramento ambiental.
 ****************************************************************************/

#include "arduino.h"
#include "board.h"
#include "hal_init.h"

void setup(void)
{
  /* Inicializa os recursos da HAL, incluindo o SysTick. */
  init();

  /* Configura os LEDs da placa. */
  pinMode(BOARD_PIN_LED_GREEN, OUTPUT);
  pinMode(BOARD_PIN_LED_RED, OUTPUT);
  pinMode(BOARD_PIN_LED_YELLOW, OUTPUT);
}

void loop(void)
{
  digitalWrite(BOARD_PIN_LED_GREEN, HIGH);
  digitalWrite(BOARD_PIN_LED_RED, LOW);
  digitalWrite(BOARD_PIN_LED_YELLOW, LOW);
  delay(1000);

  digitalWrite(BOARD_PIN_LED_GREEN, LOW);
  digitalWrite(BOARD_PIN_LED_RED, HIGH);
  digitalWrite(BOARD_PIN_LED_YELLOW, LOW);
  delay(1000);

  digitalWrite(BOARD_PIN_LED_GREEN, LOW);
  digitalWrite(BOARD_PIN_LED_RED, LOW);
  digitalWrite(BOARD_PIN_LED_YELLOW, HIGH);
  delay(1000);
}
