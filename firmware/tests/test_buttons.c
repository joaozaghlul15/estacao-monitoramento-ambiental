/****************************************************************************
 * tests/test_buttons.c
 *
 * Testes do driver de botoes da Estacao de Monitoramento Ambiental.
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "buttons.h"
#include "board.h"
#include "digital_io.h"

/****************************************************************************
 * Private Data
 ****************************************************************************/

static uint32_t g_fake_ms = 0U;

static uint8_t g_button1_state = HIGH;
static uint8_t g_button2_state = HIGH;

/****************************************************************************
 * Mock Functions
 ****************************************************************************/

uint32_t millis(void)
{
  return g_fake_ms;
}

void pinMode(uint8_t pin, uint8_t mode)
{
  (void)pin;
  (void)mode;
}

void digitalWrite(uint8_t pin, uint8_t value)
{
  (void)pin;
  (void)value;
}

uint8_t digitalRead(uint8_t pin)
{
  if (pin == BOARD_PIN_BUTTON_1)
    {
      return g_button1_state;
    }

  if (pin == BOARD_PIN_BUTTON_2)
    {
      return g_button2_state;
    }

  return HIGH;
}

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static void reset_test(void)
{
  g_fake_ms = 0U;
  g_button1_state = HIGH;
  g_button2_state = HIGH;

  buttons_init();
}

static void test_debounce(void)
{
  reset_test();

  g_button1_state = LOW;

  g_fake_ms = 10U;
  buttons_task(g_fake_ms);
  assert(buttons_get_event() == BTN_NONE);

  g_fake_ms = 34U;
  buttons_task(g_fake_ms);
  assert(buttons_get_event() == BTN_NONE);

  g_fake_ms = 35U;
  buttons_task(g_fake_ms);
  assert(buttons_get_event() == BTN1_PRESS);

  printf("test_debounce: OK\n");
}

static void test_button2_short_press(void)
{
  reset_test();

  g_button2_state = LOW;

  g_fake_ms = 0U;
  buttons_task(g_fake_ms);

  g_fake_ms = 25U;
  buttons_task(g_fake_ms);

  g_button2_state = HIGH;

  g_fake_ms = 525U;
  buttons_task(g_fake_ms);

  g_fake_ms = 550U;
  buttons_task(g_fake_ms);

  assert(buttons_get_event() == BTN2_SHORT);
  assert(buttons_get_event() == BTN_NONE);

  printf("test_button2_short_press: OK\n");
}

static void test_button2_medium_press(void)
{
  reset_test();

  g_button2_state = LOW;

  g_fake_ms = 0U;
  buttons_task(g_fake_ms);

  g_fake_ms = 25U;
  buttons_task(g_fake_ms);

  g_button2_state = HIGH;

  g_fake_ms = 2025U;
  buttons_task(g_fake_ms);

  g_fake_ms = 2050U;
  buttons_task(g_fake_ms);

  assert(buttons_get_event() == BTN_NONE);

  printf("test_button2_medium_press: OK\n");
}

static void test_button2_long_press(void)
{
  reset_test();

  g_button2_state = LOW;

  g_fake_ms = 0U;
  buttons_task(g_fake_ms);

  g_fake_ms = 25U;
  buttons_task(g_fake_ms);

  g_fake_ms = 5025U;
  buttons_task(g_fake_ms);

  assert(buttons_get_event() == BTN2_LONG);
  assert(buttons_get_event() == BTN_NONE);

  printf("test_button2_long_press: OK\n");
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int main(void)
{
  test_debounce();
  test_button2_short_press();
  test_button2_medium_press();
  test_button2_long_press();

  printf("Todos os testes de botoes passaram!\n");

  return 0;
}
