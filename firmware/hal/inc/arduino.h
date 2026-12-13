#ifndef __HAL_INC_ARDUINO_H
#define __HAL_INC_ARDUINO_H

#include <stdint.h>

#define INPUT  0
#define OUTPUT 1

#define LOW    0
#define HIGH   1

void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t value);
uint8_t digitalRead(uint8_t pin);

void setup(void);
void loop(void);

#endif /* __HAL_INC_ARDUINO_H */
