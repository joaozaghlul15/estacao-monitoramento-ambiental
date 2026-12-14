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
#define APP_SENSOR_FAIL_MAX       3U

#define APP_INICIA_MS             40000U

#endif /* __APP_INC_APP_CONFIG_H */
