/****************************************************************************
 * app/src/app.c
 *
 * Implementacao da aplicacao da estacao de monitoramento ambiental.
 ****************************************************************************/

#include "arduino.h"
#include "board.h"
#include "i2c_bus.h"

/****************************************************************************
 * Private Data
 ****************************************************************************/

/* Validacao da etapa 5 na placa, conferida pelo gdb depois do setup():
 *   g_i2c_init_ret   -> 0 (I2C_BUS_OK)
 *   g_bme280_ret     -> 0 e g_bme280_chip_id -> 0x60
 *   g_ssd1306_ret    -> 0 (o OLED respondeu em 0x3C)
 * Se o BME280 estiver em 0x77, g_bme280_addr mostra isso. */

int g_i2c_init_ret = -100;
int g_bme280_ret = -100;
int g_ssd1306_ret = -100;
uint8_t g_bme280_addr;
uint8_t g_bme280_chip_id;

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static void i2c_selftest(void)
{
  g_i2c_init_ret = i2c_bus_init();

  g_bme280_addr = BOARD_I2C_ADDR_BME280;
  g_bme280_ret = i2c_bus_read_reg(g_bme280_addr, 0xD0,
                                  &g_bme280_chip_id, 1);
  if (g_bme280_ret != I2C_BUS_OK)
    {
      g_bme280_addr = BOARD_I2C_ADDR_BME280_ALT;
      g_bme280_ret = i2c_bus_read_reg(g_bme280_addr, 0xD0,
                                      &g_bme280_chip_id, 1);
    }

  g_ssd1306_ret = i2c_bus_write(BOARD_I2C_ADDR_SSD1306, 0, 0);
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

  /* Etapa 5: teste do I2C1 (chip ID do BME280 e resposta do OLED) */

  i2c_selftest();
}

void loop(void)
{
  digitalWrite(BOARD_PIN_LED_GREEN, HIGH);
  digitalWrite(BOARD_PIN_LED_RED, LOW);
  digitalWrite(BOARD_PIN_LED_YELLOW, LOW);
  delay(1000);

  digitalWrite(BOARD_PIN_LED_GREEN, LOW);
  digitalWrite(BOARD_PIN_LED_RED, HIGH);
  digitalWrite(BOARD_PIN_LED_YELLOW, LOW);
  delay(1000);

  digitalWrite(BOARD_PIN_LED_GREEN, LOW);
  digitalWrite(BOARD_PIN_LED_RED, LOW);
  digitalWrite(BOARD_PIN_LED_YELLOW, HIGH);
  delay(1000);
}
