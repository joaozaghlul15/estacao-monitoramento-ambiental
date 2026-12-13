#include "arduino.h"
#include "board.h"
#include <stdint.h>

static void app_delay(void)
{
  volatile uint32_t i;

  for (i = 0; i < 1000000U; i++)
    {
    }
}

void app_setup(void)
{
  pinMode(BOARD_PIN_LED_GREEN, OUTPUT);
  pinMode(BOARD_PIN_LED_RED, OUTPUT);
  pinMode(BOARD_PIN_LED_YELLOW, OUTPUT);
}

void app_loop(void)
{
  digitalWrite(BOARD_PIN_LED_GREEN, HIGH);
  digitalWrite(BOARD_PIN_LED_RED, LOW);
  digitalWrite(BOARD_PIN_LED_YELLOW, LOW);
  app_delay();

  digitalWrite(BOARD_PIN_LED_GREEN, LOW);
  digitalWrite(BOARD_PIN_LED_RED, HIGH);
  digitalWrite(BOARD_PIN_LED_YELLOW, LOW);
  app_delay();

  digitalWrite(BOARD_PIN_LED_GREEN, LOW);
  digitalWrite(BOARD_PIN_LED_RED, LOW);
  digitalWrite(BOARD_PIN_LED_YELLOW, HIGH);
  app_delay();
}
