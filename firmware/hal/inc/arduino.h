/****************************************************************************
 * hal/inc/arduino.h
 *
 *   Header guarda-chuva da HAL, no estilo Arduino. A aplicacao inclui apenas
 *   este arquivo: ele traz a API de pinos (digital_io.h), as funcoes de
 *   tempo e as duas funcoes que o main.c chama, setup() e loop().
 *
 ****************************************************************************/

#ifndef __HAL_INC_ARDUINO_H
#define __HAL_INC_ARDUINO_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

#include "digital_io.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/****************************************************************************
 * Name: setup
 *
 * Description:
 *   Executada uma unica vez, pelo main.c, depois de init(). Configura os
 *   pinos e os drivers da aplicacao. Definida em app/src/app.c.
 *
 * Returned Value:
 *   Nenhum.
 *
 ****************************************************************************/

void setup(void);

/****************************************************************************
 * Name: loop
 *
 * Description:
 *   Executada repetidamente, pelo main.c, depois de setup(). Contem o que a
 *   aplicacao faz a cada volta. Definida em app/src/app.c.
 *
 * Returned Value:
 *   Nenhum.
 *
 ****************************************************************************/

void loop(void);

/* Temporizacao */

/****************************************************************************
 * Name: millis
 *
 * Description:
 *   Devolve quantos milissegundos se passaram desde init(). O contador de
 *   32 bits da a volta de 0xFFFFFFFF para 0. Definida em hal/src/delay.c.
 *
 * Returned Value:
 *   Tempo em milissegundos.
 *
 ****************************************************************************/

uint32_t millis(void);

/****************************************************************************
 * Name: delay
 *
 * Description:
 *   Espera, sem tratar nenhuma outra tarefa, pelo menos ms milissegundos.
 *   Definida em hal/src/delay.c.
 *
 * Input Parameters:
 *   ms - tempo de espera, em milissegundos
 *
 * Returned Value:
 *   Nenhum.
 *
 ****************************************************************************/

void delay(uint32_t ms);

#endif /* __HAL_INC_ARDUINO_H */