/****************************************************************************
 * app/inc/app_config.h
 *
 * Constantes de configuracao e regras de negocio da aplicacao.
 ****************************************************************************/

#ifndef __APP_INC_APP_CONFIG_H
#define __APP_INC_APP_CONFIG_H

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define APP_TEMP_MODERATE_C       27
#define APP_TEMP_HIGH_C           32
#define APP_TEMP_HYSTERESIS_C     1

#define APP_BEEP_PERIOD_MOD_MS    3600000U
#define APP_BEEP_PERIOD_HIGH_MS   1800000U

/* Lembrete "Beba Agua!": a cada APP_WATER_PERIOD_MS o buzzer toca
 * APP_WATER_BEEPS bipes e o OLED mostra a mensagem em letras grandes por
 * APP_WATER_MSG_MS. A mensagem tambem aparece em todo bipe de alerta, e
 * esse bipe reinicia a contagem do lembrete (nao toca duas vezes seguidas). */

#define APP_WATER_PERIOD_MS       60000U
#define APP_WATER_MSG_MS          5000U
#define APP_WATER_BEEPS           1U

#define APP_BEEP_ON_MS            150U
#define APP_BEEP_OFF_MS           150U

#define APP_SENSOR_PERIOD_MS      2000U
#define APP_SENSOR_FAIL_MAX       3U

#endif /* __APP_INC_APP_CONFIG_H */
