/****************************************************************************
 * app/src/ui.c
 *
 *   Implementacao das telas do OLED da Estacao de Monitoramento Ambiental.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

#include "ui.h"
#include "ssd1306.h"
#include "ssd1306_font.h"
#include "format.h"

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static int ui_render(void)
{
  return ssd1306_update();
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: ui_show_measurements
 *
 * Description:
 *   Exibe temperatura, umidade, pressao e indice de calor.
 *
 ****************************************************************************/

int ui_show_measurements(const struct bme280_sample *sample,
                          int32_t heat_c_x100)
{
  char temp[FORMAT_DEC1_MAX_LEN];
  char hum[FORMAT_DEC1_MAX_LEN];
  char press[FORMAT_DEC1_MAX_LEN];
  char heat[FORMAT_DEC1_MAX_LEN];

  if (sample == 0)
    {
      return ui_show_error(-1);
    }

  (void)format_dec1(temp, sizeof(temp), sample->temp_c_x100 / 10);
  (void)format_dec1(hum, sizeof(hum), (int32_t)(sample->hum_x100 / 10U));
  (void)format_dec1(press, sizeof(press),
                    (int32_t)(sample->press_pa / 10U));
  (void)format_dec1(heat, sizeof(heat), heat_c_x100 / 10);

  ssd1306_clear();

  ssd1306_set_cursor(0, 0);
  ssd1306_puts("MEDICOES");

  ssd1306_set_cursor(0, 1);
  ssd1306_puts("Temp: ");
  ssd1306_puts(temp);
  ssd1306_puts(" " SSD1306_DEGREE_STR "C");

  ssd1306_set_cursor(0, 2);
  ssd1306_puts("Umid: ");
  ssd1306_puts(hum);
  ssd1306_puts(" %");

  ssd1306_set_cursor(0, 3);
  ssd1306_puts("Press: ");
  ssd1306_puts(press);
  ssd1306_puts(" hPa");

  ssd1306_set_cursor(0, 4);
  ssd1306_puts("Indice: ");
  ssd1306_puts(heat);
  ssd1306_puts(" " SSD1306_DEGREE_STR "C");

  return ui_render();
}

/****************************************************************************
 * Name: ui_show_status
 *
 * Description:
 *   Exibe o nivel atual de alerta.
 *
 ****************************************************************************/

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

  return ui_render();
}

/****************************************************************************
 * Name: ui_show_reconfig
 *
 * Description:
 *   Exibe mensagem durante a reconfiguracao do sensor.
 *
 ****************************************************************************/

int ui_show_reconfig(void)
{
  ssd1306_clear();

  ssd1306_set_cursor(0, 2);
  ssd1306_puts("Reconfigurando");

  ssd1306_set_cursor(0, 3);
  ssd1306_puts("sensor...");

  return ui_render();
}

/****************************************************************************
 * Name: ui_show_error
 *
 * Description:
 *   Exibe falha na comunicacao ou leitura do sensor.
 *
 ****************************************************************************/

int ui_show_error(int code)
{
  char error[FORMAT_INT_MAX_LEN];

  (void)format_int(error, sizeof(error), code);

  ssd1306_clear();

  ssd1306_set_cursor(0, 1);
  ssd1306_puts("FALHA NO SENSOR");

  ssd1306_set_cursor(0, 3);
  ssd1306_puts("Codigo: ");
  ssd1306_puts(error);

  ssd1306_set_cursor(0, 5);
  ssd1306_puts("Verifique sensor");

  return ui_render();
}
