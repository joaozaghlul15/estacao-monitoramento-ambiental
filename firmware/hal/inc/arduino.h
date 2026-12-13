#ifndef __HAL_INC_ARDUINO_H
#define __HAL_INC_ARDUINO_H

#include <stdint.h>
#include "digital_io.h"


#define INPUT  0
#define OUTPUT 1

#define LOW    0
#define HIGH   1

void setup(void);
void loop(void);

uint32_t millis(void);
void delay(uint32_t ms);

#endif /* __HAL_INC_ARDUINO_H */
