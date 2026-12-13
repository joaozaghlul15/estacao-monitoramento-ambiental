/****************************************************************************
 * armv7m/inc/armv7m_systick.h
 *
 * Driver do SysTick: gera um tick periodico e conta quantos ticks se
 * passaram desde que foi ligado.
 ****************************************************************************/

#ifndef __ARMV7M_INC_ARMV7M_SYSTICK_H
#define __ARMV7M_INC_ARMV7M_SYSTICK_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: armv7m_systick_init
 *
 * Description:
 *   Configura e liga o SysTick para gerar um tick a cada "reload" ciclos
 *   do clock do processador.
 *
 * Input Parameters:
 *   reload - ciclos de clock por tick, de 2 a 16777216 (2^24)
 *
 * Returned Value:
 *   0 se configurou; -1 se reload for invalido (nada e alterado)
 *
 ****************************************************************************/

int armv7m_systick_init(uint32_t reload);

/****************************************************************************
 * Name: armv7m_systick_gettick
 *
 * Description:
 *   Devolve quantos ticks se passaram desde armv7m_systick_init().
 *
 * Returned Value:
 *   Contador de ticks de 32 bits; da a volta de 0xFFFFFFFF para 0.
 *
 ****************************************************************************/

uint32_t armv7m_systick_gettick(void);

#endif /* __ARMV7M_INC_ARMV7M_SYSTICK_H */

