/****************************************************************************
 * tests/test_ui.c
 *
 *   Testes das telas do OLED que tem desenho proprio. Hoje: "Beba Agua!",
 *   em letras grandes cobrindo a tela, com o acento do A desenhado.
 *   Com -v o teste imprime a tela em ASCII.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "board.h"
#include "mock_i2c_bus.h"
#include "ssd1306.h"
#include "ui.h"

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static void print_screen(void)
{
  uint8_t x;
  uint8_t y;

  for (y = 0; y < SSD1306_HEIGHT; y++)
    {
      for (x = 0; x < SSD1306_WIDTH; x++)
        {
          putchar(ssd1306_get_pixel(x, y) ? '#' : '.');
        }

      putchar('\n');
    }
}

/* Existe algum pixel aceso no retangulo [x0, x1] x [y0, y1]? */

static int any_on(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1)
{
  uint8_t x;
  uint8_t y;

  for (y = y0; y <= y1; y++)
    {
      for (x = x0; x <= x1; x++)
        {
          if (ssd1306_get_pixel(x, y))
            {
              return 1;
            }
        }
    }

  return 0;
}

static void test_drink_water(int verbose)
{
  mock_i2c_bus_reset();
  assert(mock_i2c_bus_add_device(BOARD_I2C_ADDR_SSD1306) == 0);
  assert(ssd1306_init() == SSD1306_OK);

  assert(ui_show_drink_water() == SSD1306_OK);

  if (verbose)
    {
      print_screen();
    }

  /* Cobre a tela: ha pixels na primeira e na ultima linha, e perto das
   * bordas esquerda e direita. */

  assert(any_on(0, 0, 127, 0));
  assert(any_on(0, 63, 127, 63));
  assert(any_on(0, 0, 10, 63));
  assert(any_on(117, 0, 127, 63));
  assert(!any_on(0, 0, 9, 63));
  assert(!any_on(118, 0, 127, 63));

  /* "Beba": B de 20x28 em x = 18; topo do B aceso. */

  assert(ssd1306_get_pixel(18, 0) == 1);
  assert(ssd1306_get_pixel(17, 0) == 0);

  /* Faixa entre as linhas: so o acento (sobre o A, x de 10 a 29). */

  assert(any_on(10, 29, 29, 34));
  assert(!any_on(34, 28, 127, 35));
  assert(!any_on(0, 28, 127, 28));
  assert(!any_on(0, 35, 127, 35));

  /* "Agua!": A comeca em x = 10, y = 36; a coluna 0 do A (0x7E) tem a
   * linha 1 acesa, a linha 0 apagada. */

  assert(ssd1306_get_pixel(10, 36) == 0);
  assert(ssd1306_get_pixel(10, 40) == 1);
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int main(int argc, char *argv[])
{
  int verbose = argc > 1 && strcmp(argv[1], "-v") == 0;

  test_drink_water(verbose);

  printf("Todos os testes da UI passaram!\n");

  return 0;
}
