#ifndef __APP_INC_APP_CONFIG_H
#define __APP_INC_APP_CONFIG_H

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define APP_TEMP_LIMIT_MODERATE_C       27U
#define APP_TEMP_LIMIT_HIGH_C            32U
#define APP_TEMP_HYSTERESIS_C            1U

#define APP_BEEP_PERIOD_NORMAL_MS        3600000U
#define APP_BEEP_PERIOD_HIGH_MS          1800000U

#define APP_SENSOR_READ_PERIOD_MS        2000U

#define APP_BUTTON_DEBOUNCE_MS           25U
#define APP_BUTTON_SHORT_MAX_MS          2000U
#define APP_BUTTON_LONG_PRESS_MS         5000U

#endif /* __APP_INC_APP_CONFIG_H */
