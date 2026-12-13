#ifndef __ARMV7M_INC_ARMV7M_H
#define __ARMV7M_INC_ARMV7M_H

#include <stdint.h>
#include "armv7m_nvic.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define getreg32(a)      (*(volatile uint32_t *)(a))
#define putreg32(v,a)    (*(volatile uint32_t *)(a) = (v))

/****************************************************************************
 * Inline Functions
 ****************************************************************************/

static inline void modifyreg32(uintptr_t addr, uint32_t clearbits,
                               uint32_t setbits)
{
  uint32_t regval;

  regval  = getreg32(addr);
  regval &= ~clearbits;
  regval |= setbits;
  putreg32(regval, addr);
}
#endif /* __ARMV7M_INC_ARMV7M_H */
