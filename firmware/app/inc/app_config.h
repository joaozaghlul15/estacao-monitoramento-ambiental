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

#define APP_SENSOR_PERIOD_MS      2000U

#define APP_BTN_DEBOUNCE_MS       25U
#define APP_BTN_LONG_PRESS_MS     5000U

/* Botao 2: abaixo de APP_BTN_SHORT_MAX_MS e toque curto; de
 * APP_BTN_SHORT_MAX_MS ate abaixo de APP_BTN_LONG_PRESS_MS nao ha evento. */

#define APP_BTN_SHORT_MAX_MS      2000U

#endif /* __APP_INC_APP_CONFIG_H */
