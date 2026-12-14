/****************************************************************************
 * app/src/app.c
 *
 * Implementacao da aplicacao da estacao de monitoramento ambiental.
 ****************************************************************************/

#include "arduino.h"
#include "app_config.h"
#include "board.h"
#include "bme280.h"
#include "format.h"
#include "i2c_bus.h"
#include "ssd1306.h"
#include "ssd1306_font.h"

/****************************************************************************
 * Private Data
 ****************************************************************************/

/* Validacao da etapa 6 na placa, conferida pelo gdb (por exemplo com
 * "display g_bme280_sample" e um breakpoint no fim de sensor_task):
 *   g_i2c_init_ret     -> 0 (I2C_BUS_OK)
 *   g_bme280_init_ret  -> 0 (BME280_OK)
 *   g_bme280_read_ret  -> 0 a cada APP_SENSOR_PERIOD_MS
 *   g_bme280_sample    -> temp_c_x100, hum_x100 e press_pa, para comparar
 *                         com o termometro de referencia
 *   g_bme280_reads / g_bme280_errors contam as leituras boas e as falhas.
 * O LED verde acende com leitura boa e o vermelho com falha. */

int g_i2c_init_ret = -100;
int g_bme280_init_ret = -100;
int g_bme280_read_ret = -100;
struct bme280_sample g_bme280_sample;
uint32_t g_bme280_reads;
uint32_t g_bme280_errors;

/* Validacao da etapa 7: a cada leitura do sensor a tela de teste e
 * redesenhada com os valores (ou o codigo de erro) e enviada ao display.
 *   g_ssd1306_init_ret   -> 0 (SSD1306_OK); se o display nao respondeu no
 *                           boot, o init e tentado de novo a cada periodo
 *   g_ssd1306_update_ret -> 0 a cada atualizacao */

int g_ssd1306_init_ret = -100;
int g_ssd1306_update_ret = -100;

static uint32_t g_last_read_ms;
static uint8_t g_have_sample;

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/* Centesimos para decimos com arredondamento (metade para longe do zero):
 * 2508 -> 251, -2505 -> -251. */

static int32_t x100_to_x10(int32_t value)
{
  if (value >= 0)
    {
      return (value + 5) / 10;
    }

  return (value - 5) / 10;
}

/* Escreve na linha page: rotulo, numero em decimos e unidade. */

static void oled_line_dec1(uint8_t page, const char *label, int32_t tenths,
                           const char *unit)
{
  char num[FORMAT_DEC1_MAX_LEN];

  format_dec1(num, sizeof(num), tenths);
  ssd1306_set_cursor(0, page);
  ssd1306_puts(label);
  ssd1306_puts(num);
  ssd1306_puts(unit);
}

/* Tela de teste da etapa 7: titulo, ultima amostra do BME280 e contador
 * de leituras, ou o codigo de erro do sensor. Monta tudo no framebuffer e
 * manda uma vez. */

static void oled_task(void)
{
  char num[FORMAT_INT_MAX_LEN];

  if (g_ssd1306_init_ret != SSD1306_OK)
    {
      g_ssd1306_init_ret = ssd1306_init();
      if (g_ssd1306_init_ret != SSD1306_OK)
        {
          return;
        }
    }

  ssd1306_clear();
  ssd1306_puts("Estacao Ambiental\n");
  ssd1306_puts("Etapa 7: OLED");

  if (g_bme280_read_ret == BME280_OK && g_have_sample)
    {
      oled_line_dec1(3, "T:  ", x100_to_x10(g_bme280_sample.temp_c_x100),
                     " " SSD1306_DEGREE_STR "C");
      oled_line_dec1(4, "UR: ",
                     x100_to_x10((int32_t)g_bme280_sample.hum_x100), " %");

      /* Pa / 10 = decimos de hPa: 100656 Pa -> 10066 -> 1006,6 hPa */

      oled_line_dec1(5, "P:  ",
                     x100_to_x10((int32_t)g_bme280_sample.press_pa), " hPa");
    }
  else if (g_bme280_read_ret != BME280_OK)
    {
      format_int(num, sizeof(num), g_bme280_read_ret);
      ssd1306_set_cursor(0, 3);
      ssd1306_puts("Sensor: erro ");
      ssd1306_puts(num);
    }
  else
    {
      ssd1306_set_cursor(0, 3);
      ssd1306_puts("Aguardando leitura...");
    }

  format_int(num, sizeof(num), (int32_t)g_bme280_reads);
  ssd1306_set_cursor(0, 7);
  ssd1306_puts("Leituras: ");
  ssd1306_puts(num);

  g_ssd1306_update_ret = ssd1306_update();
  if (g_ssd1306_update_ret != SSD1306_OK)
    {
      /* Display desconectado ou travado: reinicia no proximo periodo */

      g_ssd1306_init_ret = g_ssd1306_update_ret;
    }
}

/* Le o sensor a cada APP_SENSOR_PERIOD_MS, sem bloquear. Se o init falhou
 * (sensor desconectado no boot), tenta de novo no lugar da leitura. */

static void sensor_task(uint32_t now)
{
  if ((uint32_t)(now - g_last_read_ms) < APP_SENSOR_PERIOD_MS)
    {
      return;
    }

  g_last_read_ms = now;

  if (g_bme280_init_ret != BME280_OK)
    {
      g_bme280_init_ret = bme280_init();
      g_bme280_read_ret = g_bme280_init_ret;
    }
  else
    {
      g_bme280_read_ret = bme280_read(&g_bme280_sample);
    }

  if (g_bme280_read_ret == BME280_OK)
    {
      g_bme280_reads++;
      g_have_sample = 1;
    }
  else
    {
      g_bme280_errors++;
    }

  digitalWrite(BOARD_PIN_LED_GREEN, g_bme280_read_ret == BME280_OK);
  digitalWrite(BOARD_PIN_LED_RED, g_bme280_read_ret != BME280_OK);

  oled_task();
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void setup(void)
{
  /* Configura os LEDs da placa. */
  pinMode(BOARD_PIN_LED_GREEN, OUTPUT);
  pinMode(BOARD_PIN_LED_RED, OUTPUT);
  pinMode(BOARD_PIN_LED_YELLOW, OUTPUT);

  digitalWrite(BOARD_PIN_LED_GREEN, LOW);
  digitalWrite(BOARD_PIN_LED_RED, LOW);
  digitalWrite(BOARD_PIN_LED_YELLOW, LOW);

  /* Etapa 6: BME280. A primeira leitura sai APP_SENSOR_PERIOD_MS depois,
   * com folga para a primeira medicao do sensor (cerca de 10 ms). */

  g_i2c_init_ret = i2c_bus_init();
  g_bme280_init_ret = bme280_init();

  /* Etapa 7: OLED. Ate a primeira leitura a tela mostra so o titulo. */

  g_ssd1306_init_ret = ssd1306_init();
  if (g_ssd1306_init_ret == SSD1306_OK)
    {
      ssd1306_puts("Estacao Ambiental\n");
      ssd1306_puts("Etapa 7: OLED\n\n");
      ssd1306_puts("Aguardando sensor...");
      g_ssd1306_update_ret = ssd1306_update();
    }

  g_last_read_ms = millis();
}

void loop(void)
{
  sensor_task(millis());
}
