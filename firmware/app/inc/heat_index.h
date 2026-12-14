/****************************************************************************
 * app/inc/heat_index.h
 *
 *   Indice de calor da NOAA (equacao de Rothfusz), so com inteiros. Funcao
 *   pura: nao depende de hardware e e testada no PC.
 *
 ****************************************************************************/

#ifndef __APP_INC_HEAT_INDEX_H
#define __APP_INC_HEAT_INDEX_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/****************************************************************************
 * Name: heat_index_c_x100
 *
 * Description:
 *   Calcula o indice de calor.
 *
 * Input Parameters:
 *   temp_c_x100 - temperatura em centesimos de grau C (-4000 a 6000)
 *   hum_x100    - umidade relativa em centesimos de % (0 a 10000)
 *
 * Returned Value:
 *   Indice de calor em centesimos de grau C. Entradas fora da faixa sao
 *   limitadas a ela.
 *
 ****************************************************************************/

int32_t heat_index_c_x100(int32_t temp_c_x100, uint32_t hum_x100);

#endif /* __APP_INC_HEAT_INDEX_H */
