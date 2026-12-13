/****************************************************************************
 * armv7m/inc/armv7m_nvic.h
 *
 * Registradores do SysTick e do NVIC do nucleo Cortex-M4.
 ****************************************************************************/

#ifndef __ARMV7M_INC_ARMV7M_NVIC_H
#define __ARMV7M_INC_ARMV7M_NVIC_H

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/


/* SysTick: periferico do nucleo Cortex-M4, nao do chip da ST. */

#define ARMV7M_SYSTICK_BASE          0xE000E010

#define ARMV7M_SYSTICK_CTRL_OFFSET   0x0000
#define ARMV7M_SYSTICK_LOAD_OFFSET   0x0004
#define ARMV7M_SYSTICK_VAL_OFFSET    0x0008
#define ARMV7M_SYSTICK_CALIB_OFFSET  0x000C

#define ARMV7M_SYSTICK_CTRL \
  (ARMV7M_SYSTICK_BASE + ARMV7M_SYSTICK_CTRL_OFFSET)
#define ARMV7M_SYSTICK_LOAD \
  (ARMV7M_SYSTICK_BASE + ARMV7M_SYSTICK_LOAD_OFFSET)
#define ARMV7M_SYSTICK_VAL \
  (ARMV7M_SYSTICK_BASE + ARMV7M_SYSTICK_VAL_OFFSET)
#define ARMV7M_SYSTICK_CALIB \
  (ARMV7M_SYSTICK_BASE + ARMV7M_SYSTICK_CALIB_OFFSET)

#define SYSTICK_CTRL_ENABLE      (1U << 0)
#define SYSTICK_CTRL_TICKINT     (1U << 1)
#define SYSTICK_CTRL_CLKSOURCE   (1U << 2)
#define SYSTICK_CTRL_COUNTFLAG   (1U << 16)

#define SYSTICK_LOAD_MASK        0x00FFFFFF


/* NVIC: registradores de controle de interrupcoes. */

#define ARMV7M_NVIC_BASE          0xE000E100

#define ARMV7M_NVIC_ISER_OFFSET   0x0000
#define ARMV7M_NVIC_ICER_OFFSET   0x0080
#define ARMV7M_NVIC_IPR_OFFSET    0x0300

#define ARMV7M_NVIC_ISER \
  (ARMV7M_NVIC_BASE + ARMV7M_NVIC_ISER_OFFSET)
#define ARMV7M_NVIC_ICER \
  (ARMV7M_NVIC_BASE + ARMV7M_NVIC_ICER_OFFSET)
#define ARMV7M_NVIC_IPR \
  (ARMV7M_NVIC_BASE + ARMV7M_NVIC_IPR_OFFSET)

#endif /* __ARMV7M_INC_ARMV7M_NVIC_H */
