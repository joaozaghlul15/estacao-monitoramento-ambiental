/****************************************************************************
 * app/src/app.c
 *
 * Implementacao da aplicacao da estacao de monitoramento ambiental.
 ****************************************************************************/

#include "arduino.h"
#include "app_config.h"
#include "board.h"
#include "bme280.h"
#include "i2c_bus.h"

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

static uint32_t g_last_read_ms;

/****************************************************************************
 * Private Functions
 ****************************************************************************/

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
    }
  else
    {
      g_bme280_errors++;
    }

  digitalWrite(BOARD_PIN_LED_GREEN, g_bme280_read_ret == BME280_OK);
  digitalWrite(BOARD_PIN_LED_RED, g_bme280_read_ret != BME280_OK);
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
  g_last_read_ms = millis();
}

void loop(void)
{
  sensor_task(millis());
}
