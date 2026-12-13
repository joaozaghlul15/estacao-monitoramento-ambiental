#ifndef __BSP_INC_BOARD_H
#define __BSP_INC_BOARD_H

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define BOARD_SYSCLK_HZ       16000000U

#define BOARD_LED_ON          1
#define BOARD_LED_OFF         0

/* O LED da placa (PC13) acende com nivel baixo. */

#define BOARD_LED_BUILTIN_ON  0
#define BOARD_LED_BUILTIN_OFF 1

#define BOARD_PIN_LED_BUILTIN 0
#define BOARD_PIN_LED_GREEN   1
#define BOARD_PIN_LED_RED     2
#define BOARD_PIN_LED_YELLOW  3

#define BOARD_PIN_BUTTON_1    4
#define BOARD_PIN_BUTTON_2    5
#define BOARD_PIN_BUZZER      6

#endif /* __BSP_INC_BOARD_H */
