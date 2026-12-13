#include "board.h"
#include "stm32_gpio.h"

/****************************************************************************
 * Private Types
 ****************************************************************************/

struct bsp_gpio_pin
{
  uint8_t port;
  uint8_t pin;
};

/****************************************************************************
 * Private Data
 ****************************************************************************/

static const struct bsp_gpio_pin g_board_pins[] =
{
  [BOARD_PIN_LED_BUILTIN] = {2, 13}, /* LED interno PC13 */
  [BOARD_PIN_LED_GREEN]   = {0, 1},  /* LED verde PA1 */
  [BOARD_PIN_LED_RED]     = {0, 2},  /* LED vermelho PA2 */
  [BOARD_PIN_LED_YELLOW]  = {0, 3},  /* LED amarelo PA3 */
  [BOARD_PIN_BUTTON_1]    = {1, 0},  /* Botao PB0 */
  [BOARD_PIN_BUTTON_2]    = {1, 1},  /* Botao PB1 */
  [BOARD_PIN_BUZZER]      = {1, 8}   /* Buzzer PB8 */
};

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void bsp_gpio_config(uint8_t pin, uint8_t mode, uint8_t pull)
{
  if (pin >= sizeof(g_board_pins) / sizeof(g_board_pins[0]))
    {
      return;
    }

  stm32_gpio_config(g_board_pins[pin].port,
                    g_board_pins[pin].pin,
                    mode,
                    pull);
}

uint8_t bsp_gpio_read(uint8_t pin)
{
  if (pin >= sizeof(g_board_pins) / sizeof(g_board_pins[0]))
    {
      return 0;
    }

  return stm32_gpio_read(g_board_pins[pin].port,
                         g_board_pins[pin].pin);
}

void bsp_gpio_write(uint8_t pin, uint8_t value)
{
  if (pin >= sizeof(g_board_pins) / sizeof(g_board_pins[0]))
    {
      return;
    }

  stm32_gpio_write(g_board_pins[pin].port,
                   g_board_pins[pin].pin,
                   value);
}
