/****************************************************************************
 * hal/src/delay.c
 *
 * Implementacao das funcoes de tempo da HAL.
 ****************************************************************************/
/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>
#include "arduino.h"
#include "armv7m_systick.h"

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: millis
 *
 * Description:
 *   Retorna o numero de milissegundos desde a inicializacao do SysTick.
 *
 ****************************************************************************/

uint32_t millis(void)
{
  return armv7m_systick_gettick();
}
/****************************************************************************
 * Name: delay
 *
 * Description:
 *   Aguarda o tempo especificado em milissegundos.
 *
 * Input Parameters:
 *   ms - tempo de espera em milissegundos.
 *
 ****************************************************************************/

void delay(uint32_t ms)
{
  uint32_t start = millis();

   while ((uint32_t)(millis() - start) < ms)
    {
    }
}
