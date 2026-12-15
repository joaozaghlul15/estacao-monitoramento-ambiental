/****************************************************************************
 * app/src/app.c
 *
 *   Aplicacao da Estacao de Monitoramento Ambiental. Orquestra os drivers:
 *   le AHT20 (temperatura e umidade) e BMP280 (pressao), calcula o indice
 *   de calor, aplica as regras de alerta e atualiza LEDs, buzzer e OLED.
 *   Nada bloqueia: o tempo vem de millis().
 *
 *   Um ciclo de leitura tem duas etapas, para nao esperar os 80 ms do AHT20:
 *     sensor_start()   a cada APP_SENSOR_PERIOD_MS: le o BMP280 e dispara o
 *                      AHT20;
 *     sensor_collect() AHT20_MEAS_TIME_MS depois: le o AHT20 e atualiza tudo.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

#include "arduino.h"
#include "app_config.h"
#include "alerts.h"
#include "aht20.h"
#include "bmp280.h"
#include "buttons.h"
#include "buzzer.h"
#include "heat_index.h"
#include "i2c_bus.h"
#include "leds.h"
#include "ssd1306.h"
#include "ui.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

 enum inicia_oled_impressao
{
  INICIA_NONE,
  INICIA_AGUARDA,
  INICIA_RECONFIG,
  INICIA_MUTE,
};

/****************************************************************************
 * Public Diagnostic Data 
 ****************************************************************************/

int g_i2c_init_ret = -100;
int g_bmp280_init_ret = -100;
int g_aht20_init_ret = -100;
int g_bmp280_read_ret = -100;
int g_aht20_read_ret = -100;

struct bmp280_sample g_bmp280_sample;
struct aht20_sample g_aht20_sample;
int32_t g_heat_index_c_x100;

uint32_t g_sensor_reads;
uint32_t g_sensor_errors;

int g_ssd1306_init_ret = -100;
int g_ssd1306_update_ret = -100;

/****************************************************************************
 * Private Data
 ****************************************************************************/

static uint32_t g_last_read_ms;   /* inicio do ultimo ciclo */
static uint32_t g_trigger_ms;     /* instante do disparo do AHT20 */
static uint8_t g_measuring;       /* 1 entre o disparo e a coleta */
static uint8_t g_have_sample;     /* ha leitura valida para mostrar */
static uint8_t g_screen = UI_SCREEN_TEMP_HI;
static uint8_t g_fail_streak;     /* ciclos seguidos com falha */
static enum inicia_oled_impressao g_inicia_oled_impressao;   /* Estado atual do inicia_oled */
static uint32_t g_inicia_ms;      /* garante que variável estática começa zerada.*/
static uint32_t g_boot_ms;        /* instante em que o sistema iniciou */
static uint8_t g_booting;         /* 1 durante a inicializacao */
static uint8_t g_boot_beeps;      /* quantos bipes de boot ja tocaram */
static uint8_t g_pending_beeps;   /* alerta adiado ate o fim do boot */
static uint32_t g_water_msg_until; /*guarda até quando a mensagem deverá permanecer na tela.*/
static uint8_t g_water_msg_active; /*Indica se a mensagem está ativa.*/

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static int app_sensors_failed(void)
{
  return g_aht20_read_ret != AHT20_OK || g_bmp280_read_ret != BMP280_OK;
}

/* Codigo mostrado na tela de falha: o do AHT20 primeiro, que alimenta o
 * indice de calor e os alertas. */

static int app_error_code(void)
{
  if (g_aht20_read_ret != AHT20_OK)
    {
      return g_aht20_read_ret;
    }

  return g_bmp280_read_ret;
}

/* Liga os LEDs conforme a faixa de alerta atual. */

static void app_update_leds(void)
{
  switch (alerts_level())
    {
      case ALERTS_MODERATE:
        leds_set(LED_GREEN, 0U);
        leds_set(LED_RED, 0U);
        leds_yellow_blink(0U);
        leds_set(LED_YELLOW, 1U);
        break;

      case ALERTS_HIGH:
        leds_set(LED_GREEN, 0U);
        leds_set(LED_RED, 1U);
        leds_yellow_blink(1U);
        break;

      case ALERTS_NORMAL:
      default:
        leds_yellow_blink(0U);
        leds_set(LED_YELLOW, 0U);
        leds_set(LED_RED, 0U);
        leds_set(LED_GREEN, 1U);
        break;
    }
}

/* Sem leitura valida nao ha faixa para indicar: apaga os LEDs. */

static void app_leds_off(void)
{
  leds_yellow_blink(0U);
  leds_set(LED_YELLOW, 0U);
  leds_set(LED_RED, 0U);
  leds_set(LED_GREEN, 0U);
}

/* Inicializa o barramento e so os sensores que ainda nao estao prontos. */

static void app_sensors_init(void)
{
  g_i2c_init_ret = i2c_bus_init();

  if (g_i2c_init_ret != I2C_BUS_OK)
    {
      g_bmp280_init_ret = g_i2c_init_ret;
      g_aht20_init_ret = g_i2c_init_ret;
    }
  else
    {
      if (g_bmp280_init_ret != BMP280_OK)
        {
          g_bmp280_init_ret = bmp280_init();
        }

      if (g_aht20_init_ret != AHT20_OK)
        {
          g_aht20_init_ret = aht20_init();
        }
    }

  g_bmp280_read_ret = g_bmp280_init_ret;
  g_aht20_read_ret = g_aht20_init_ret;
}

/* Inicializa ou recupera o OLED e mostra a tela que cabe ao estado atual. */

static void app_render_ui(void)
{
  if (g_ssd1306_init_ret != SSD1306_OK)
    {
      g_ssd1306_init_ret = ssd1306_init();

      if (g_ssd1306_init_ret != SSD1306_OK)
        {
          return;
        }
    }

  if (g_inicia_oled_impressao != INICIA_NONE)
    {
      if ((int32_t)(g_inicia_ms - millis()) > 0)
        {
          if (g_inicia_oled_impressao == INICIA_AGUARDA)
            {
              g_ssd1306_update_ret = ui_show_waiting();
            }
          else if (g_inicia_oled_impressao == INICIA_RECONFIG)
            {
              g_ssd1306_update_ret = ui_show_reconfig();
            }
          else
            {
              g_ssd1306_update_ret = ui_show_mute();
            }

          if (g_ssd1306_update_ret != SSD1306_OK)
            {
              g_ssd1306_init_ret = g_ssd1306_update_ret;
            }

          return;
        }

      g_inicia_oled_impressao = INICIA_NONE;
    }
  
  if (g_water_msg_active != 0U)
    {
      if ((int32_t)(g_water_msg_until - millis()) > 0)
        {
          g_ssd1306_update_ret = ui_show_water_alert();
          return;
        }

    g_water_msg_active = 0U;
    }  
    
  if (app_sensors_failed())
    {
      g_ssd1306_update_ret = ui_show_error(app_error_code());
    }
  else if (g_screen == UI_SCREEN_STATUS)
    {
      g_ssd1306_update_ret = ui_show_status(alerts_level());
    }
  else if (g_have_sample != 0U)
    {
      switch (g_screen)
        {
          case UI_SCREEN_TEMP_HI:
            g_ssd1306_update_ret =
              ui_imprim_temp_IC(g_aht20_sample.temp_c_x100,
                                g_heat_index_c_x100);
            break;

          case UI_SCREEN_HUM_PRESS:
            g_ssd1306_update_ret =
              ui_imprim_hum_press(g_aht20_sample.hum_x100,
                                  g_bmp280_sample.press_pa);
            break;

          case UI_SCREEN_TEMP_HUM:
            g_ssd1306_update_ret =
              ui_imprim_temp_hum(g_aht20_sample.temp_c_x100,
                                 g_aht20_sample.hum_x100);
            break;

          case UI_SCREEN_MEASUREMENTS:
          default:
            g_ssd1306_update_ret =
              ui_show_measurements(g_aht20_sample.temp_c_x100,
                                   g_aht20_sample.hum_x100,
                                   g_bmp280_sample.press_pa,
                                   g_heat_index_c_x100);
            break;
        }
    }
  else
    {
      g_ssd1306_update_ret = ui_show_waiting();
    }

  if (g_ssd1306_update_ret != SSD1306_OK)
    {
      g_ssd1306_init_ret = g_ssd1306_update_ret;
    }
}

static void app_start_water_alert(uint8_t beeps)
{
    uint32_t on_ms = APP_BEEP_MS;
    uint32_t off_ms = APP_BEEP_MS;

    if (beeps == 0U)
    {
        return;
    }

    /* Faixa elevada: apenas um beep mais longo */
    if (alerts_level() == ALERTS_HIGH)
    {
        beeps = 1U;
        on_ms = APP_BEEP_HIGH_MS;
    }

    /* Inicia o buzzer */
    buzzer_beep(beeps, on_ms, off_ms);

    /* Duração da impressão */
    g_water_msg_until = millis() + 5000U;
    g_water_msg_active = 1U;
    /* Atualiza o OLED imediatamente */
    app_render_ui();
}

static void app_water_alert_task(uint32_t now)
{
    if (g_water_msg_active != 0U)
    {
        if ((int32_t)(now - g_water_msg_until) >= 0)
        {
            g_water_msg_active = 0U;
            app_render_ui();
        }
    }
}


/* Fim de um ciclo com leitura valida dos dois sensores. */

static void app_cycle_ok(void)
{
  enum alerts_level_e old_level;
  uint8_t beeps;
  uint32_t now = millis();

  g_sensor_reads++;
  g_have_sample = 1U;
  g_fail_streak = 0U;

  g_heat_index_c_x100 = heat_index_c_x100(g_aht20_sample.temp_c_x100,
                                          g_aht20_sample.hum_x100);

  old_level = alerts_level();
  beeps = alerts_update(g_heat_index_c_x100, now);

  if (g_booting != 0U)
    {
      /* Durante o boot (splash + bipes de inicializacao): nao toca
       * agora para nao cortar os bipes curtos/longo. Guarda o pedido
       * em g_pending_beeps para o app_boot_task tocar depois. */
      if (beeps != 0U)
        {
          g_pending_beeps = beeps;
        }
    }
  else if (alerts_level() == ALERTS_NORMAL && old_level != ALERTS_NORMAL)
    {
      buzzer_stop();
    }
  else if (beeps != 0U)
{
    app_start_water_alert(beeps);
}

  app_update_leds();
  app_render_ui();
}

/* Fim de um ciclo com falha. Depois de APP_SENSOR_FAIL_MAX ciclos seguidos,
 * o sensor que falhou e marcado para ser inicializado de novo no proximo
 * ciclo (cobre sensor que perdeu energia ou foi religado). */

static void app_cycle_fail(void)
{
  g_sensor_errors++;
  g_have_sample = 0U;
  g_measuring = 0U;
  app_leds_off();

  g_fail_streak++;

  if (g_fail_streak >= APP_SENSOR_FAIL_MAX)
    {
      g_fail_streak = 0U;

      if (g_bmp280_read_ret != BMP280_OK)
        {
          g_bmp280_init_ret = g_bmp280_read_ret;
        }

      if (g_aht20_read_ret != AHT20_OK)
        {
          g_aht20_init_ret = g_aht20_read_ret;
        }
    }

  app_render_ui();
}

/* Etapa 1 do ciclo: le o BMP280 e dispara o AHT20, sem esperar. */

static void sensor_start(void)
{
  g_last_read_ms = millis();

  /* Algum sensor nao esta pronto: tenta recuperar no lugar da leitura. */

  if (g_bmp280_init_ret != BMP280_OK || g_aht20_init_ret != AHT20_OK)
    {
      app_sensors_init();

      if (app_sensors_failed())
        {
          app_cycle_fail();
        }
      else
        {
          /* Voltaram: a primeira leitura sai no proximo periodo. */

          g_fail_streak = 0U;
          app_render_ui();
        }

      return;
    }

  g_bmp280_read_ret = bmp280_read(&g_bmp280_sample);
  g_aht20_read_ret = aht20_start();

  if (g_aht20_read_ret != AHT20_OK)
    {
      app_cycle_fail();
      return;
    }

  g_trigger_ms = millis();
  g_measuring = 1U;
}

/* Etapa 2: o AHT20 ja mediu. BUSY e tentado de novo a cada volta do loop,
 * ate AHT20_MEAS_TIMEOUT_MS. */

static void sensor_collect(void)
{
  uint32_t waited = (uint32_t)(millis() - g_trigger_ms);

  if (waited < AHT20_MEAS_TIME_MS)
    {
      return;
    }

  g_aht20_read_ret = aht20_collect(&g_aht20_sample);

  if (g_aht20_read_ret == AHT20_ERR_BUSY && waited < AHT20_MEAS_TIMEOUT_MS)
    {
      return;
    }

  g_measuring = 0U;

  if (app_sensors_failed())
    {
      app_cycle_fail();
    }
  else
    {
      app_cycle_ok();
    }
}

/* Trata os eventos do driver dos botoes. */

static void app_buttons_task(uint32_t now)
{
  buttons_task(now);

  switch (buttons_get_event())
    {
      case BTN1_PRESS:
        alerts_silence();
        buzzer_stop();
        g_pending_beeps = 0U;
        g_water_msg_active = 0U;
        g_inicia_oled_impressao = INICIA_MUTE;
        g_inicia_ms = millis() + APP_MUTE_MSG_MS;
        app_render_ui();
        break;

      case BTN2_SHORT:
        g_screen = (uint8_t)((g_screen + 1U) % UI_SCREEN_COUNT);   /* avanca 1, volta a 0 depois do ultimo */
        app_render_ui();                                            /* redesenha a tela nova */
        break;

      case BTN2_LONG:

        g_inicia_oled_impressao = INICIA_RECONFIG; /* muda o estado do inicia_oled_impressao para "reconfigurando", quando solicitado o comando.*/ 
        g_inicia_ms = millis() + APP_INICIA_MS;
        
        g_boot_ms = g_inicia_ms - APP_INICIA_MS;
        g_booting = 1U;
        g_boot_beeps = 0U;
        g_pending_beeps = 0U;
        buzzer_stop();/* Grava em g_inicia_ms o tempo que a impressao de reinicia deve permanecer */

        g_i2c_init_ret = i2c_bus_init();

        if (g_i2c_init_ret == I2C_BUS_OK)
          {
            g_bmp280_init_ret = bmp280_reconfigure();
            g_aht20_init_ret = aht20_init();
          }
        else
          {
            g_bmp280_init_ret = g_i2c_init_ret;
            g_aht20_init_ret = g_i2c_init_ret;
          }

        g_bmp280_read_ret = g_bmp280_init_ret;
        g_aht20_read_ret = g_aht20_init_ret;

        g_have_sample = 0U;
        g_measuring = 0U;
        g_fail_streak = 0U;
        g_last_read_ms = millis();

        if (app_sensors_failed())
          {
            app_leds_off();
          }

        app_render_ui();
        break;

      default:
        break;
    }
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/
static void app_boot_task(uint32_t now)
{
  uint32_t elapsed;

  if (g_booting == 0U)
    {
      return;
    }

  elapsed = (uint32_t)(now - g_boot_ms);

  if (g_boot_beeps < APP_BOOT_BEEP_COUNT)
    {
      if (elapsed >= (g_boot_beeps + 1U) * APP_BOOT_BEEP_INTERVAL_MS)
        {
          g_boot_beeps++;
          buzzer_beep(1U,
            APP_BOOT_BEEP_MS,
            APP_BEEP_MS);
        }
    }
  else if (elapsed >= APP_INICIA_MS + APP_BOOT_ALERT_GAP_MS)
    {
      g_booting = 0U;
      if (g_pending_beeps != 0U)
        {
          app_start_water_alert(g_pending_beeps);
          g_pending_beeps = 0U;
}
        }
}
void setup(void)
{
  leds_init();
  buttons_init();
  buzzer_init();
  alerts_init();

  /* Os sensores precisam de ~40 ms depois de energizados. delay() e
   * permitido aqui: so na inicializacao. */

  delay(50U);

  app_sensors_init();

  g_ssd1306_init_ret = ssd1306_init();

  g_inicia_oled_impressao = INICIA_AGUARDA; 
  g_inicia_ms = millis() + APP_INICIA_MS;

  g_boot_ms = g_inicia_ms - APP_INICIA_MS;
  g_booting = 1U;
  g_boot_beeps = 0U;
  g_pending_beeps = 0U;

  g_last_read_ms = millis();
  app_render_ui();
}

void loop(void)
{
    uint32_t now = millis();

    app_buttons_task(now);

    if (g_measuring != 0U)
    {
        sensor_collect();
    }
    else if ((uint32_t)(now - g_last_read_ms) >= APP_SENSOR_PERIOD_MS)
    {
        sensor_start();
    }

    now = millis();

    app_boot_task(now);
    app_water_alert_task(now);
    leds_task(now);
    buzzer_task(now);
}
