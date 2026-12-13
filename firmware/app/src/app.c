
#include "arduino.h"
#include "board.h"

void setup(void)
{
  pinMode(BOARD_PIN_LED_GREEN, OUTPUT);
  pinMode(BOARD_PIN_LED_RED, OUTPUT);
  pinMode(BOARD_PIN_LED_YELLOW, OUTPUT);
}

void loop(void)
{
  digitalWrite(BOARD_PIN_LED_GREEN, HIGH);
  digitalWrite(BOARD_PIN_LED_RED, LOW);
  digitalWrite(BOARD_PIN_LED_YELLOW, LOW);
  delay(500U);

  digitalWrite(BOARD_PIN_LED_GREEN, LOW);
  digitalWrite(BOARD_PIN_LED_RED, HIGH);
  digitalWrite(BOARD_PIN_LED_YELLOW, LOW);
  delay(500U);

  digitalWrite(BOARD_PIN_LED_GREEN, LOW);
  digitalWrite(BOARD_PIN_LED_RED, LOW);
  digitalWrite(BOARD_PIN_LED_YELLOW, HIGH);
  delay(500U);
}

