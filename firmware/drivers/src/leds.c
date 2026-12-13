/****************************************************************************
 * drivers/src/leds.c
 *
 * Driver dos LEDs da Estacao de Monitoramento Ambiental.
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "leds.h"
#include "arduino.h"
#include "board.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define LEDS_YELLOW_BLINK_MS  500U

/****************************************************************************
 * Private Data
 ****************************************************************************/

static uint8_t g_yellow_blink = 0U;
static uint8_t g_yellow_state = LOW;
static uint32_t g_yellow_last_ms = 0U;

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void leds_init(void)
{
  pinMode(BOARD_PIN_LED_GREEN, OUTPUT);
  pinMode(BOARD_PIN_LED_RED, OUTPUT);
  pinMode(BOARD_PIN_LED_YELLOW, OUTPUT);

  digitalWrite(BOARD_PIN_LED_GREEN, LOW);
  digitalWrite(BOARD_PIN_LED_RED, LOW);
  digitalWrite(BOARD_PIN_LED_YELLOW, LOW);

  g_yellow_blink = 0U;
  g_yellow_state = LOW;
  g_yellow_last_ms = millis();
}

void leds_set(uint8_t led, uint8_t on)
{
  uint8_t pin;
  uint8_t level = (on != 0U) ? HIGH : LOW;

  switch (led)
    {
      case LED_GREEN:
        pin = BOARD_PIN_LED_GREEN;
        break;

      case LED_RED:
        pin = BOARD_PIN_LED_RED;
        break;

      case LED_YELLOW:
        pin = BOARD_PIN_LED_YELLOW;
        g_yellow_blink = 0U;
        g_yellow_state = level;
        break;

      default:
        return;
    }

  digitalWrite(pin, level);
}

void leds_yellow_blink(uint8_t enable)
{
  uint8_t next = (enable != 0U) ? 1U : 0U;

  if (next == g_yellow_blink)
    {
      if (next == 0U)
        {
          g_yellow_state = LOW;
          digitalWrite(BOARD_PIN_LED_YELLOW, LOW);
        }

      return;
    }

  g_yellow_blink = next;
  g_yellow_last_ms = millis();

  if (next != 0U)
    {
      g_yellow_state = HIGH;
      digitalWrite(BOARD_PIN_LED_YELLOW, HIGH);
    }
  else
    {
      g_yellow_state = LOW;
      digitalWrite(BOARD_PIN_LED_YELLOW, LOW);
    }
}

void leds_task(uint32_t now)
{
  if (g_yellow_blink == 0U)
    {
      return;
    }

  if ((uint32_t)(now - g_yellow_last_ms) >= LEDS_YELLOW_BLINK_MS)
    {
      g_yellow_last_ms = now;
      g_yellow_state = (g_yellow_state == HIGH) ? LOW : HIGH;
      digitalWrite(BOARD_PIN_LED_YELLOW, g_yellow_state);
    }
}
