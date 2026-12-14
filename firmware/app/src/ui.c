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

/* Monta em "buf" uma linha com rotulo + numero: "Temp: 25,1".
 * Devolve o comprimento em caracteres (sem '\0'). */

static uint32_t ui_build_line(char *buf, uint32_t size, const char *label,
                              int32_t tenths)
{
  char num[FORMAT_DEC1_MAX_LEN];          /* buffer temporario do numero ("25,1") */
  uint32_t len = 0;                       /* comprimento atual da linha montada */
  const char *p;                          /* ponteiro de iteracao */

  (void)format_dec1(num, sizeof(num), tenths);    /* converte decimos para texto ("25,1") */

  for (p = label; *p != '\0' && len + 1U < size; p++)   /* copia o rotulo */
    { buf[len++] = *p; }

  for (p = num; *p != '\0' && len + 1U < size; p++)     /* copia o numero */
    { buf[len++] = *p; }

  buf[len] = '\0';                        /* termina a string */
  return len;                             /* devolve o comprimento */
}

/* Desenha "buf" em 2x, centralizado horizontalmente, na pagina "page". */

static void ui_draw_scaled_centered(uint8_t page, const char *buf, uint32_t len)
{
  uint32_t total_w = len * (uint32_t)SSD1306_FONT_ADVANCE * 2U;   /* largura total em px (12 px por char em 2x) */
  uint32_t x = (total_w >= SSD1306_WIDTH) ? 0U                    /* se nao couber, comeca em 0 */
                                          : (SSD1306_WIDTH - total_w) / 2U;  /* senao centraliza */

  ssd1306_set_cursor((uint8_t)x, page);   /* posiciona o cursor do framebuffer */
  ssd1306_scala_all(buf, 2U);           /* desenha em 2x (fonte 12x16) */
}

int ui_imprim_temp_IC(int32_t temp_c_x100, int32_t heat_c_x100)
{
  char buf[24];                                                              /* buffer da linha ("Temp: 25,1") */
  uint32_t len;                                                              /* comprimento montado */

  ssd1306_clear();                                                           /* apaga o framebuffer */

  len = ui_build_line(buf, sizeof(buf), "Temp: ", ui_div10(temp_c_x100));    /* "Temp: 25,1" */
  ui_draw_scaled_centered(1U, buf, len);                                     /* metade de cima (pag 1) */

  len = ui_build_line(buf, sizeof(buf), "IC: ", ui_div10(heat_c_x100));      /* "IC: 26,5" */
  ui_draw_scaled_centered(5U, buf, len);                                     /* metade de baixo (pag 5) */

  return ssd1306_update();                                                   /* envia ao display */
}

int ui_imprim_hum_press(uint32_t hum_x100, uint32_t press_pa)
{
  char buf[24];
  uint32_t len;

  ssd1306_clear();

  len = ui_build_line(buf, sizeof(buf), "Umid: ", ui_div10((int32_t)hum_x100));   /* "Umid: 50,0" */
  ui_draw_scaled_centered(1U, buf, len);                                          /* metade de cima */

  len = ui_build_line(buf, sizeof(buf), "P: ", ui_div10((int32_t)press_pa));      /* "P: 1006,6" */
  ui_draw_scaled_centered(5U, buf, len);                                          /* metade de baixo */

  return ssd1306_update();
}

int ui_imprim_temp_hum(int32_t temp_c_x100, uint32_t hum_x100)
{
  char buf[24];
  uint32_t len;

  ssd1306_clear();

  len = ui_build_line(buf, sizeof(buf), "Temp: ", ui_div10(temp_c_x100));         /* "Temp: 25,1" */
  ui_draw_scaled_centered(1U, buf, len);                                          /* metade de cima */

  len = ui_build_line(buf, sizeof(buf), "Umid: ", ui_div10((int32_t)hum_x100));   /* "Umid: 50,0" */
  ui_draw_scaled_centered(5U, buf, len);                                          /* metade de baixo */

  return ssd1306_update();
}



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
