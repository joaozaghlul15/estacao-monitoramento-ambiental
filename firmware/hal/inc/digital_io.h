#ifndef __HAL_INC_DIGITAL_IO_H
#define __HAL_INC_DIGITAL_IO_H

#include <stdint.h>

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t value);
uint8_t digitalRead(uint8_t pin);

#endif /* __HAL_INC_DIGITAL_IO_H */
