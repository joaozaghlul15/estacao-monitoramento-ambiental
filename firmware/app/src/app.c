/****************************************************************************
 * app/src/app.c
 *
 *   Implementacao da aplicacao da estacao de monitoramento ambiental.
 *   Le o modulo AHT+BMP280 (BMP280 em 0x77 para T e P, AHT20 em 0x38 para
 *   UR), calcula o indice de calor e mostra no OLED.
 *
 ****************************************************************************/

#include "arduino.h"
#include "app_config.h"
#include "board.h"
#include "bmp280.h"
#include "aht20.h"
#include "format.h"
#include "heat_index.h"
#include "i2c_bus.h"
#include "ssd1306.h"
#include "ssd1306_font.h"

/****************************************************************************
 * Private Data
 ****************************************************************************/

/* Validacao na placa, conferida pelo gdb (por exemplo com
 * "display g_bmp280_sample" e um breakpoint no fim de sensor_task):
 *   g_i2c_init_ret     -> 0 (I2C_BUS_OK)
 *   g_bmp280_init_ret  -> 0 (BMP280_OK)
 *   g_bmp280_read_ret  -> 0 a cada APP_SENSOR_PERIOD_MS
 *   g_bmp280_sample    -> temp_c_x100 e press_pa
 *   g_aht20_init_ret   -> 0 (AHT20_OK)
 *   g_aht20_read_ret   -> 0 a cada APP_SENSOR_PERIOD_MS
 *   g_aht20_sample     -> temp_c_x100 e hum_x100
 *   g_heat_c_x100      -> indice de calor (BMP280 T + AHT20 UR)
 *   g_bmp280_reads / g_bmp280_errors contam as leituras boas e falhas.
 * LED verde aceso com ambos os sensores OK, vermelho com falha. */

int g_i2c_init_ret = -100;
int g_bmp280_init_ret = -100;
int g_bmp280_read_ret = -100;
struct bmp280_sample g_bmp280_sample;
uint32_t g_bmp280_reads;
uint32_t g_bmp280_errors;

int g_aht20_init_ret = -100;
int g_aht20_read_ret = -100;
struct aht20_sample g_aht20_sample;
uint32_t g_aht20_reads;
uint32_t g_aht20_errors;

int32_t g_heat_c_x100;

/* Validacao da Etapa 7: a cada leitura do sensor a tela de teste e
 * redesenhada com os valores (ou o codigo de erro) e enviada ao display.
 *   g_ssd1306_init_ret   -> 0 (SSD1306_OK); se o display nao respondeu no
 *                           boot, o init e tentado de novo a cada periodo
 *   g_ssd1306_update_ret -> 0 a cada atualizacao */

int g_ssd1306_init_ret = -100;
int g_ssd1306_update_ret = -100;

static uint32_t g_last_read_ms;
static uint8_t g_have_bmp_sample;
static uint8_t g_have_aht_sample;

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

/* Tela de teste: titulo, leitura do modulo AHT+BMP280 (T/UR/P/HI) e
 * contador de leituras, ou o codigo de erro do sensor. Monta tudo no
 * framebuffer e manda uma vez. */

static void oled_task(void)
{
  char num[FORMAT_INT_MAX_LEN];
  int bmp_ok = (g_bmp280_read_ret == BMP280_OK);
  int aht_ok = (g_aht20_read_ret == AHT20_OK);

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
  ssd1306_puts("Modulo AHT+BMP280");

  if (bmp_ok && aht_ok && g_have_bmp_sample && g_have_aht_sample)
    {
      oled_line_dec1(3, "T:  ", x100_to_x10(g_bmp280_sample.temp_c_x100),
                     " " SSD1306_DEGREE_STR "C");
      oled_line_dec1(4, "UR: ",
                     x100_to_x10((int32_t)g_aht20_sample.hum_x100), " %");

      /* Pa / 10 = decimos de hPa: 100656 Pa -> 10066 -> 1006,6 hPa */

      oled_line_dec1(5, "P:  ",
                     x100_to_x10((int32_t)g_bmp280_sample.press_pa), " hPa");

      oled_line_dec1(6, "HI: ", x100_to_x10(g_heat_c_x100),
                     " " SSD1306_DEGREE_STR "C");
    }
  else if (!bmp_ok && g_bmp280_read_ret != BMP280_OK)
    {
      format_int(num, sizeof(num), g_bmp280_read_ret);
      ssd1306_set_cursor(0, 3);
      ssd1306_puts("BMP280 erro ");
      ssd1306_puts(num);
    }
  else if (!aht_ok && g_aht20_read_ret != AHT20_OK)
    {
      format_int(num, sizeof(num), g_aht20_read_ret);
      ssd1306_set_cursor(0, 3);
      ssd1306_puts("AHT20 erro ");
      ssd1306_puts(num);
    }
  else
    {
      ssd1306_set_cursor(0, 3);
      ssd1306_puts("Aguardando leitura...");
    }

  format_int(num, sizeof(num), (int32_t)g_bmp280_reads);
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

/* Le os dois sensores a cada APP_SENSOR_PERIOD_MS, sem bloquear. Se o
 * init de um deles falhou no boot, tenta de novo no lugar da leitura. */

static void sensor_task(uint32_t now)
{
  int all_ok;

  if ((uint32_t)(now - g_last_read_ms) < APP_SENSOR_PERIOD_MS)
    {
      return;
    }

  g_last_read_ms = now;

  /* BMP280 (T e P) */

  if (g_bmp280_init_ret != BMP280_OK)
    {
      g_bmp280_init_ret = bmp280_init();
      g_bmp280_read_ret = g_bmp280_init_ret;
    }
  else
    {
      g_bmp280_read_ret = bmp280_read(&g_bmp280_sample);
    }

  if (g_bmp280_read_ret == BMP280_OK)
    {
      g_bmp280_reads++;
      g_have_bmp_sample = 1;
    }
  else
    {
      g_bmp280_errors++;
    }

  /* AHT20 (T e UR) */

  if (g_aht20_init_ret != AHT20_OK)
    {
      g_aht20_init_ret = aht20_init();
      g_aht20_read_ret = g_aht20_init_ret;
    }
  else
    {
      g_aht20_read_ret = aht20_read(&g_aht20_sample);
    }

  if (g_aht20_read_ret == AHT20_OK)
    {
      g_aht20_reads++;
      g_have_aht_sample = 1;
    }
  else
    {
      g_aht20_errors++;
    }

  /* Indice de calor: usa a temperatura do BMP280 e a umidade do AHT20.
   * So calcula quando ambos os sensores tem amostra. */

  if (g_have_bmp_sample && g_have_aht_sample)
    {
      g_heat_c_x100 = heat_index_c_x100(g_bmp280_sample.temp_c_x100,
                                        g_aht20_sample.hum_x100);
    }

  all_ok = (g_bmp280_read_ret == BMP280_OK) &&
           (g_aht20_read_ret == AHT20_OK);

  digitalWrite(BOARD_PIN_LED_GREEN, all_ok);
  digitalWrite(BOARD_PIN_LED_RED, !all_ok);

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

  /* Modulo AHT+BMP280: dois chips no mesmo I2C1. BMP280 em 0x77 (T e P),
   * AHT20 em 0x38 (T e UR). A primeira leitura sai APP_SENSOR_PERIOD_MS
   * depois, com folga para a primeira medicao dos sensores. */

  g_i2c_init_ret = i2c_bus_init();
  g_bmp280_init_ret = bmp280_init();
  g_aht20_init_ret = aht20_init();

  /* OLED. Ate a primeira leitura a tela mostra so o titulo. */

  g_ssd1306_init_ret = ssd1306_init();
  if (g_ssd1306_init_ret == SSD1306_OK)
    {
      ssd1306_puts("Estacao Ambiental\n");
      ssd1306_puts("Modulo AHT+BMP280\n\n");
      ssd1306_puts("Aguardando sensor...");
      g_ssd1306_update_ret = ssd1306_update();
    }

  g_last_read_ms = millis();
}

void loop(void)
{
  sensor_task(millis());
}
