/****************************************************************************
 * drivers/src/buzzer.c
 *
 * Driver do buzzer da Estacao de Monitoramento Ambiental.
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "buzzer.h"
#include "arduino.h"
#include "board.h"

/****************************************************************************
 * Private Data
 ****************************************************************************/

static uint8_t g_beeps_remaining = 0U;
static uint8_t g_buzzer_state = 0U;

static uint32_t g_on_ms = 0U;
static uint32_t g_off_ms = 0U;
static uint32_t g_last_ms = 0U;

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void buzzer_init(void)
{
  pinMode(BOARD_PIN_BUZZER, OUTPUT);

  digitalWrite(BOARD_PIN_BUZZER, LOW);

  g_beeps_remaining = 0U;
  g_buzzer_state = 0U;

  g_on_ms = 0U;
  g_off_ms = 0U;
  g_last_ms = millis();
}

void buzzer_beep(uint8_t n, uint32_t on_ms, uint32_t off_ms)
{
  if (n == 0U)
    {
      buzzer_stop();
      return;
    }

  g_beeps_remaining = n;
  g_on_ms = on_ms;
  g_off_ms = off_ms;

  g_buzzer_state = 1U;
  g_last_ms = millis();

  digitalWrite(BOARD_PIN_BUZZER, HIGH);
}

void buzzer_stop(void)
{
  digitalWrite(BOARD_PIN_BUZZER, LOW);

  g_beeps_remaining = 0U;
  g_buzzer_state = 0U;
}

void buzzer_task(uint32_t now)
{
  if (g_beeps_remaining == 0U)
    {
      return;
    }

  if (g_buzzer_state == 1U)
    {
      if ((uint32_t)(now - g_last_ms) >= g_on_ms)
        {
          digitalWrite(BOARD_PIN_BUZZER, LOW);

          g_buzzer_state = 0U;
          g_last_ms = now;

          g_beeps_remaining--;
        }
    }
  else
    {
      if (g_beeps_remaining == 0U)
        {
          return;
        }

      if ((uint32_t)(now - g_last_ms) >= g_off_ms)
        {
          digitalWrite(BOARD_PIN_BUZZER, HIGH);

          g_buzzer_state = 1U;
          g_last_ms = now;
        }
    }
}
