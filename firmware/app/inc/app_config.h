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
#define APP_TEMP_HYSTERESIS_C     0

#define APP_BEEP_PERIOD_MOD_MS    60000U
#define APP_BEEP_PERIOD_HIGH_MS   30000U
#define APP_BOOT_LAST_BEEP_MS     1000U
#define APP_BOOT_FIRST_BEEP_MS    1000U

#define APP_SENSOR_PERIOD_MS      2000U
#define APP_SENSOR_FAIL_MAX       3U

#define APP_INICIA_MS             15000U
#define APP_MUTE_MSG_MS           5000U   /* mensagem "Buzzer mute" na tela apos BTN1 */
#define APP_BEEP_MS               150U
#define APP_BOOT_BEEP_COUNT       3U
#define APP_BOOT_BEEP_INTERVAL_MS (APP_INICIA_MS / APP_BOOT_BEEP_COUNT)
#define APP_BOOT_ALERT_GAP_MS     1000U

#define APP_BOOT_ALERT_GAP_MS     1000U

#endif /* __APP_INC_APP_CONFIG_H */
