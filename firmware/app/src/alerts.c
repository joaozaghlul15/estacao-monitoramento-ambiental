/****************************************************************************
 * app/src/alerts.c
 *
 *   Implementacao das regras de alerta (ver alerts.h). A faixa sobe no
 *   limite e so desce APP_TEMP_HYSTERESIS_C abaixo dele.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "alerts.h"
#include "app_config.h"

/****************************************************************************
 * Private Data
 ****************************************************************************/

static enum alerts_level_e g_level;
static uint8_t g_silenced;
static uint32_t g_last_beep_ms;

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/* Faixa de um indice, com os limites deslocados para baixo por offset. */

static enum alerts_level_e alerts_classify(int32_t heat, int32_t offset)
{
  if (heat >= APP_TEMP_HIGH_C * 100 - offset)
    {
      return ALERTS_HIGH;
    }

  if (heat >= APP_TEMP_MODERATE_C * 100 - offset)
    {
      return ALERTS_MODERATE;
    }

  return ALERTS_NORMAL;
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void alerts_init(void)
{
  g_level = ALERTS_NORMAL;
  g_silenced = 0;
  g_last_beep_ms = 0;
}

uint8_t alerts_update(int32_t heat_c_x100, uint32_t now)
{
  enum alerts_level_e up = alerts_classify(heat_c_x100, 0);
  enum alerts_level_e down =
    alerts_classify(heat_c_x100, APP_TEMP_HYSTERESIS_C * 100);
  enum alerts_level_e level = g_level;
  uint32_t period;

  if (up > level)
    {
      level = up;
    }
  else if (down < level)
    {
      level = down;
    }

  period = level == ALERTS_HIGH ? APP_BEEP_PERIOD_HIGH_MS
                                : APP_BEEP_PERIOD_MOD_MS;

  if (level != g_level)
    {
      g_level = level;
      g_silenced = 0;
    }
  else if (g_silenced || (uint32_t)(now - g_last_beep_ms) < period)
    {
      return 0;
    }

  if (level == ALERTS_NORMAL)
    {
      return 0;
    }

  g_last_beep_ms = now;
  return level == ALERTS_HIGH ? 3 : 1;
}

void alerts_silence(void)
{
  if (g_level != ALERTS_NORMAL)
    {
      g_silenced = 1;
    }
}

enum alerts_level_e alerts_level(void)
{
  return g_level;
}
