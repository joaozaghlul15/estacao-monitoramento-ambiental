/****************************************************************************
 * app/inc/ui.h
 *
 *   Interface das telas do OLED da Estacao de Monitoramento Ambiental.
 *
 ****************************************************************************/

#ifndef __APP_INC_UI_H
#define __APP_INC_UI_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

#include "alerts.h"
#include "bme280.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define UI_SCREEN_MEASUREMENTS  0U
#define UI_SCREEN_STATUS        1U
#define UI_SCREEN_COUNT         2U

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

int ui_show_measurements(const struct bme280_sample *sample,
                          int32_t heat_c_x100);

int ui_show_status(enum alerts_level_e level);

int ui_show_reconfig(void);

int ui_show_error(int code);

#endif /* __APP_INC_UI_H */
