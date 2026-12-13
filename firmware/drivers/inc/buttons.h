/****************************************************************************
 * drivers/inc/buttons.h
 *
 * Interface do driver de botoes da Estacao de Monitoramento Ambiental.
 ****************************************************************************/

#ifndef __DRIVERS_INC_BUTTONS_H
#define __DRIVERS_INC_BUTTONS_H

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Identificadores dos botoes. */
#define BUTTON_1  0U
#define BUTTON_2  1U

/* Eventos gerados pelo driver. */
#define BTN_NONE       0U
#define BTN1_PRESS     1U
#define BTN2_SHORT     2U
#define BTN2_LONG      3U

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/****************************************************************************
 * Name: buttons_init
 *
 * Description:
 *   Initializes the GPIO pins used by the buttons.
 *
 * Input Parameters:
 *   None.
 *
 * Returned Value:
 *   None.
 ****************************************************************************/
void buttons_init(void);

/****************************************************************************
 * Name: buttons_task
 *
 * Description:
 *   Reads the buttons and processes debounce and press duration.
 *
 * Input Parameters:
 *   now - Current system time in milliseconds.
 *
 * Returned Value:
 *   None.
 ****************************************************************************/
void buttons_task(uint32_t now);

/****************************************************************************
 * Name: buttons_get_event
 *
 * Description:
 *   Returns and clears the pending button event.
 *
 * Input Parameters:
 *   None.
 *
 * Returned Value:
 *   The pending button event (BTN_NONE, BTN1_PRESS,
 *   BTN2_SHORT or BTN2_LONG).
 ****************************************************************************/
uint8_t buttons_get_event(void);

#endif /* __DRIVERS_INC_BUTTONS_H */
