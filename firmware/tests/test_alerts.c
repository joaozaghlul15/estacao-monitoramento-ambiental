#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "alerts.h"
#include "app_config.h"

static void test_hysteresis(void)
{
  alerts_init();
  assert(alerts_update(2699, 0) == 0 && alerts_level() == ALERTS_NORMAL);
  assert(alerts_update(2700, 1) == 1 && alerts_level() == ALERTS_MODERATE);
  assert(alerts_update(2600, 2) == 0 && alerts_level() == ALERTS_MODERATE);
  assert(alerts_update(3200, 3) == 3 && alerts_level() == ALERTS_HIGH);
  assert(alerts_update(3100, 4) == 0 && alerts_level() == ALERTS_HIGH);
  assert(alerts_update(3099, 5) == 1 && alerts_level() == ALERTS_MODERATE);
  assert(alerts_update(2599, 6) == 0 && alerts_level() == ALERTS_NORMAL);
  assert(alerts_update(3500, 7) == 3 && alerts_level() == ALERTS_HIGH);
  printf("test_alerts_hysteresis: OK\n");
}

static void test_periods(void)
{
  uint32_t t = UINT32_MAX - 1000U;  /* atravessa o estouro do millis */

  alerts_init();
  assert(alerts_update(2800, t) == 1);
  assert(alerts_update(2800, t + APP_BEEP_PERIOD_MOD_MS - 1U) == 0);
  assert(alerts_update(2800, t + APP_BEEP_PERIOD_MOD_MS) == 1);

  alerts_init();
  assert(alerts_update(3300, t) == 3);
  assert(alerts_update(3300, t + APP_BEEP_PERIOD_HIGH_MS - 1U) == 0);
  assert(alerts_update(3300, t + APP_BEEP_PERIOD_HIGH_MS) == 3);
  printf("test_alerts_periods: OK\n");
}

static void test_silence(void)
{
  alerts_init();
  alerts_silence();  /* na faixa normal nao silencia a proxima */
  assert(alerts_update(2800, 0) == 1);
  alerts_silence();
  assert(alerts_update(2800, APP_BEEP_PERIOD_MOD_MS) == 0);
  assert(alerts_update(3300, APP_BEEP_PERIOD_MOD_MS + 1U) == 3);
  printf("test_alerts_silence: OK\n");
}

int main(void)
{
  test_hysteresis();
  test_periods();
  test_silence();
  return 0;
}
