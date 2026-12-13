
/****************************************************************************
 * drivers/src/buttons.c
 *
 * Driver dos botoes da Estacao de Monitoramento Ambiental.
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "buttons.h"
#include "app_config.h"
#include "arduino.h"
#include "board.h"

/****************************************************************************
 * Private Data
 ****************************************************************************/

struct button_state
{
  uint8_t pin;
  uint8_t raw_state;
  uint8_t stable_state;
  uint8_t long_event_sent;
  uint32_t last_change_ms;
  uint32_t press_start_ms;
};

static struct button_state g_buttons[2];

static uint8_t g_button_event = BTN_NONE;

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static void buttons_process(uint8_t button, uint32_t now)
{
  uint8_t raw;

  raw = digitalRead(g_buttons[button].pin);

  if (raw != g_buttons[button].raw_state)
    {
      g_buttons[button].raw_state = raw;
      g_buttons[button].last_change_ms = now;
    }

  if ((uint32_t)(now - g_buttons[button].last_change_ms) >=
      APP_BTN_DEBOUNCE_MS)
    {
      if (g_buttons[button].stable_state != raw)
        {
          g_buttons[button].stable_state = raw;

          if (raw == LOW)
            {
              g_buttons[button].press_start_ms = now;
              g_buttons[button].long_event_sent = 0U;

              if (button == BUTTON_1)
                {
                  if (g_button_event == BTN_NONE)
                    {
                      g_button_event = BTN1_PRESS;
                    }
                }
            }
          else
            {
              if ((button == BUTTON_2) &&
                  (g_buttons[button].long_event_sent == 0U))
                {
                  uint32_t duration;

                  duration = now - g_buttons[button].press_start_ms;

                  if ((duration < APP_BTN_SHORT_MAX_MS) &&
                      (g_button_event == BTN_NONE))
                    {
                      g_button_event = BTN2_SHORT;
                    }
                }
            }
        }
    }

  if ((button == BUTTON_2) &&
      (g_buttons[button].stable_state == LOW) &&
      (g_buttons[button].long_event_sent == 0U))
    {
      if ((uint32_t)(now - g_buttons[button].press_start_ms) >=
          APP_BTN_LONG_PRESS_MS)
        {
          g_buttons[button].long_event_sent = 1U;

          if (g_button_event == BTN_NONE)
            {
              g_button_event = BTN2_LONG;
            }
        }
    }
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void buttons_init(void)
{
  pinMode(BOARD_PIN_BUTTON_1, INPUT_PULLUP);
  pinMode(BOARD_PIN_BUTTON_2, INPUT_PULLUP);

  g_buttons[BUTTON_1].pin = BOARD_PIN_BUTTON_1;
  g_buttons[BUTTON_2].pin = BOARD_PIN_BUTTON_2;

  g_buttons[BUTTON_1].raw_state = HIGH;
  g_buttons[BUTTON_1].stable_state = HIGH;
  g_buttons[BUTTON_2].raw_state = HIGH;
  g_buttons[BUTTON_2].stable_state = HIGH;

  g_buttons[BUTTON_1].long_event_sent = 0U;
  g_buttons[BUTTON_2].long_event_sent = 0U;

  g_buttons[BUTTON_1].last_change_ms = millis();
  g_buttons[BUTTON_2].last_change_ms = millis();

  g_buttons[BUTTON_1].press_start_ms = 0U;
  g_buttons[BUTTON_2].press_start_ms = 0U;

  g_button_event = BTN_NONE;
}

void buttons_task(uint32_t now)
{
  buttons_process(BUTTON_1, now);
  buttons_process(BUTTON_2, now);
}

uint8_t buttons_get_event(void)
{
  uint8_t event;

  event = g_button_event;
  g_button_event = BTN_NONE;

  return event;
}
