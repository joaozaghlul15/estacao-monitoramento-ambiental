#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "arduino.h"
#include "armv7m_systick.h"

static uint32_t fake_ticks;

uint32_t armv7m_systick_gettick(void)
{
  return fake_ticks++;
}

static void test_millis(void)
{
  fake_ticks = 100U;

  assert(millis() == 100U);
  assert(millis() == 101U);
  assert(millis() == 102U);

  printf("test_millis: OK\n");
}

static void test_delay(void)
{
  fake_ticks = 200U;

  delay(3U);

  assert(fake_ticks == 205U);

  printf("test_delay: OK\n");
}

static void test_delay_wrap(void)
{
  fake_ticks = UINT32_MAX - 1U;

  delay(3U);

  assert(fake_ticks == 3U);

  printf("test_delay_wrap: OK\n");
}

int main(void)
{
  test_millis();
  test_delay();
  test_delay_wrap();

  printf("Todos os testes passaram!\n");

  return 0;
}
