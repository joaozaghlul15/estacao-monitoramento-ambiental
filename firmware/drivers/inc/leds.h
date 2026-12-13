/****************************************************************************
 * drivers/inc/leds.h
 *
 * Interface do driver de LEDs da Estacao de Monitoramento Ambiental.
 ****************************************************************************/

#ifndef __DRIVERS_INC_LEDS_H
#define __DRIVERS_INC_LEDS_H

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define LED_GREEN   0U
#define LED_RED     1U
#define LED_YELLOW  2U

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/****************************************************************************
 * Name: leds_init
 *
 * Description:
 *   Initializes the GPIO pins used by the LEDs.
 *
 * Input Parameters:
 *   None.
 *
 * Returned Value:
 *   None.
 ****************************************************************************/
void leds_init(void);

/****************************************************************************
 * Name: leds_set
 *
 * Description:
 *   Turns the selected LED on or off.
 *
 * Input Parameters:
 *   led - LED identifier.
 *   on  - 1 to turn on, 0 to turn off.
 *
 * Returned Value:
 *   None.
 ****************************************************************************/
void leds_set(uint8_t led, uint8_t on);

/****************************************************************************
 * Name: leds_yellow_blink
 *
 * Description:
 *   Enables or disables non-blocking blinking of the yellow LED.
 *
 * Input Parameters:
 *   enable - 1 to enable blinking, 0 to disable it.
 *
 * Returned Value:
 *   None.
 ****************************************************************************/
void leds_yellow_blink(uint8_t enable);

/****************************************************************************
 * Name: leds_task
 *
 * Description:
 *   Updates the yellow LED blinking state based on elapsed time.
 *
 * Input Parameters:
 *   now - Current system time in milliseconds.
 *
 * Returned Value:
 *   None.
 ****************************************************************************/
void leds_task(uint32_t now);
#endif /* __DRIVERS_INC_LEDS_H */
