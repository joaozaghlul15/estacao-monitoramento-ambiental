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
