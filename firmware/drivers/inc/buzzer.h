
/****************************************************************************
 * drivers/inc/buzzer.h
 *
 * Interface do driver do buzzer da Estacao de Monitoramento Ambiental.
 ****************************************************************************/

#ifndef __DRIVERS_INC_BUZZER_H
#define __DRIVERS_INC_BUZZER_H

#include <stdint.h>

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/****************************************************************************
 * Name: buzzer_init
 *
 * Description:
 *   Initializes the GPIO pin used by the buzzer.
 *
 * Input Parameters:
 *   None.
 *
 * Returned Value:
 *   None.
 ****************************************************************************/
void buzzer_init(void);

/****************************************************************************
 * Name: buzzer_beep
 *
 * Description:
 *   Schedules a sequence of non-blocking beeps.
 *
 * Input Parameters:
 *   n      - Number of beeps.
 *   on_ms  - Beep duration in milliseconds.
 *   off_ms - Silence duration between beeps in milliseconds.
 *
 * Returned Value:
 *   None.
 ****************************************************************************/
void buzzer_beep(uint8_t n, uint32_t on_ms, uint32_t off_ms);

/****************************************************************************
 * Name: buzzer_stop
 *
 * Description:
 *   Stops the beep sequence and turns the buzzer off.
 *
 * Input Parameters:
 *   None.
 *
 * Returned Value:
 *   None.
 ****************************************************************************/
void buzzer_stop(void);

/****************************************************************************
 * Name: buzzer_task
 *
 * Description:
 *   Updates the buzzer state without blocking the application.
 *
 * Input Parameters:
 *   now - Current system time in milliseconds.
 *
 * Returned Value:
 *   None.
 ****************************************************************************/
void buzzer_task(uint32_t now);

#endif /* __DRIVERS_INC_BUZZER_H */
