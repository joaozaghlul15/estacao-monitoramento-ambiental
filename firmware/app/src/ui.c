/****************************************************************************
 * app/src/ui.c
 *
 *   Implementacao das telas do OLED (ver ui.h). Tela de 21 colunas x 8
 *   linhas (paginas).
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

#include "ui.h"
#include "format.h"
#include "ssd1306.h"
#include "ssd1306_font.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Tela "Beba Agua!": fonte 5x7 ampliada 4 vezes (20x28 pixels por letra,
 * 24 de avanco). Largura de n letras = 24 * n - 4 (sem o espaco da
 * ultima). As duas linhas ocupam 28 + 28 pixels de altura, com 8 de
 * espaco entre elas. Sem acento: a fonte so tem ASCII. */

#define UI_WATER_SCALE      4U
#define UI_WATER_ADVANCE    (SSD1306_FONT_ADVANCE * UI_WATER_SCALE)
#define UI_WATER_WIDTH(n)   (UI_WATER_ADVANCE * (n) - \
                             SSD1306_FONT_SPACING * UI_WATER_SCALE)

#define UI_WATER_LINE1      "Beba"
#define UI_WATER_LINE1_LEN  4U
#define UI_WATER_LINE1_X    \
  ((SSD1306_WIDTH - UI_WATER_WIDTH(UI_WATER_LINE1_LEN)) / 2U)
#define UI_WATER_LINE1_Y    0U

#define UI_WATER_LINE2      "Agua!"
#define UI_WATER_LINE2_LEN  5U
/* O '!' so usa a coluna do meio (2) das 5: centraliza pela tinta, que
 * termina 2 colunas ampliadas antes da largura da linha. */

#define UI_WATER_LINE2_X    \
  ((SSD1306_WIDTH - UI_WATER_WIDTH(UI_WATER_LINE2_LEN) + \
    2U * UI_WATER_SCALE) / 2U)
#define UI_WATER_LINE2_Y    36U

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/* Divide por 10 arredondando metade para longe do zero: 2508 -> 251,
 * -2505 -> -251. Serve para centesimos -> decimos e Pa -> decimos de hPa. */

static int32_t ui_div10(int32_t value)
{
  if (value >= 0)
    {
      return (value + 5) / 10;
    }

  return (value - 5) / 10;
}

/* Escreve na linha page: rotulo, numero com uma casa decimal e unidade. */

static void ui_line(uint8_t page, const char *label, int32_t tenths,
                    const char *unit)
{
  char num[FORMAT_DEC1_MAX_LEN];

  (void)format_dec1(num, sizeof(num), tenths);
  ssd1306_set_cursor(0, page);
  ssd1306_puts(label);
  ssd1306_puts(num);
  ssd1306_puts(unit);
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int ui_show_measurements(int32_t temp_c_x100, uint32_t hum_x100,
                         uint32_t press_pa, int32_t heat_c_x100)
{
  ssd1306_clear();

  ssd1306_set_cursor(0, 0);
  ssd1306_puts("MEDICOES");

  ui_line(2, "Temp:   ", ui_div10(temp_c_x100), " " SSD1306_DEGREE_STR "C");
  ui_line(3, "Umid:   ", ui_div10((int32_t)hum_x100), " %");
  ui_line(4, "Press:  ", ui_div10((int32_t)press_pa), " hPa");
  ui_line(5, "Indice: ", ui_div10(heat_c_x100), " " SSD1306_DEGREE_STR "C");

  return ssd1306_update();
}

int ui_show_status(enum alerts_level_e level)
{
  const char *status;

  switch (level)
    {
      case ALERTS_MODERATE:
        status = "MODERADO";
        break;

      case ALERTS_HIGH:
        status = "ELEVADO";
        break;

      case ALERTS_NORMAL:
      default:
        status = "NORMAL";
        break;
    }

  ssd1306_clear();

  ssd1306_set_cursor(0, 0);
  ssd1306_puts("STATUS DO ALERTA");

  ssd1306_set_cursor(0, 2);
  ssd1306_puts("Nivel: ");
  ssd1306_puts(status);

  ssd1306_set_cursor(0, 5);
  ssd1306_puts("BTN1: silenciar");

  ssd1306_set_cursor(0, 6);
  ssd1306_puts("BTN2: trocar tela");

  return ssd1306_update();
}

int ui_show_waiting(void)
{
  ssd1306_clear();

  ssd1306_set_cursor(0, 1);
  ssd1306_puts("ESTACAO AMBIENTAL");

  ssd1306_set_cursor(0, 3);
  ssd1306_puts("Aguardando");

  ssd1306_set_cursor(0, 4);
  ssd1306_puts("leitura do sensor");

  return ssd1306_update();
}

int ui_show_reconfig(void)
{
  ssd1306_clear();

  ssd1306_set_cursor(0, 2);
  ssd1306_puts("Reconfigurando");

  ssd1306_set_cursor(0, 3);
  ssd1306_puts("sensor...");

  return ssd1306_update();
}

int ui_show_error(int code)
{
  char num[FORMAT_INT_MAX_LEN];

  (void)format_int(num, sizeof(num), code);

  ssd1306_clear();

  ssd1306_set_cursor(0, 1);
  ssd1306_puts("FALHA NO SENSOR");

  ssd1306_set_cursor(0, 3);
  ssd1306_puts("Codigo: ");
  ssd1306_puts(num);

  ssd1306_set_cursor(0, 5);
  ssd1306_puts("Verifique sensor");

  return ssd1306_update();
}

int ui_show_drink_water(void)
{
  ssd1306_clear();

  ssd1306_puts_scaled(UI_WATER_LINE1_X, UI_WATER_LINE1_Y, UI_WATER_LINE1,
                      UI_WATER_SCALE);
  ssd1306_puts_scaled(UI_WATER_LINE2_X, UI_WATER_LINE2_Y, UI_WATER_LINE2,
                      UI_WATER_SCALE);

  return ssd1306_update();
}
