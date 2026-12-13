/****************************************************************************
 * tests/test_format.c
 *
 *   Testes da conversao de numero para texto (app/src/format.c): zero,
 *   positivos, negativos, os limites do int32_t, decimos (inclusive entre
 *   -1 e 0, onde a parte inteira nao tem sinal) e os limites do buffer.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "format.h"

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/* Confere texto e comprimento devolvido de uma vez. */

static void check_int(int32_t value, const char *expected)
{
  char buf[FORMAT_INT_MAX_LEN];

  assert(format_int(buf, sizeof(buf), value) == (int)strlen(expected));
  assert(strcmp(buf, expected) == 0);
}

static void check_dec1(int32_t tenths, const char *expected)
{
  char buf[FORMAT_DEC1_MAX_LEN];

  assert(format_dec1(buf, sizeof(buf), tenths) == (int)strlen(expected));
  assert(strcmp(buf, expected) == 0);
}

static void test_int(void)
{
  check_int(0, "0");
  check_int(7, "7");
  check_int(10, "10");
  check_int(1013, "1013");
  check_int(100656, "100656");
  check_int(-1, "-1");
  check_int(-42, "-42");
  check_int(INT32_MAX, "2147483647");
  check_int(INT32_MIN, "-2147483648");

  printf("test_int: OK\n");
}

static void test_dec1(void)
{
  check_dec1(0, "0,0");
  check_dec1(5, "0,5");
  check_dec1(10, "1,0");
  check_dec1(251, "25,1");
  check_dec1(1000, "100,0");
  check_dec1(10066, "1006,6");

  /* Entre -1 e 0 a parte inteira e 0: o sinal precisa aparecer mesmo
   * assim (-0,5 e nao 0,5). */

  check_dec1(-5, "-0,5");
  check_dec1(-10, "-1,0");
  check_dec1(-123, "-12,3");
  check_dec1(INT32_MAX, "214748364,7");
  check_dec1(INT32_MIN, "-214748364,8");

  printf("test_dec1: OK\n");
}

static void test_buffer_limits(void)
{
  char buf[8];

  /* "1234" precisa de 5 bytes com o '\0' */

  memset(buf, 'x', sizeof(buf));
  assert(format_int(buf, 5, 1234) == 4);
  assert(strcmp(buf, "1234") == 0);

  memset(buf, 'x', sizeof(buf));
  assert(format_int(buf, 4, 1234) == FORMAT_ERR_SIZE);
  assert(buf[0] == '\0');
  assert(buf[4] == 'x');           /* nao escreveu alem de size */

  /* O sinal conta: "-12" precisa de 4 bytes */

  assert(format_int(buf, 4, -12) == 3);
  assert(format_int(buf, 3, -12) == FORMAT_ERR_SIZE);

  /* "25,1" precisa de 5 bytes; "-0,5" tambem */

  assert(format_dec1(buf, 5, 251) == 4);
  assert(strcmp(buf, "25,1") == 0);
  assert(format_dec1(buf, 4, 251) == FORMAT_ERR_SIZE);
  assert(buf[0] == '\0');
  assert(format_dec1(buf, 5, -5) == 4);
  assert(format_dec1(buf, 4, -5) == FORMAT_ERR_SIZE);

  /* size 0 nao toca no buffer; buf NULL e recusado */

  buf[0] = 'x';
  assert(format_int(buf, 0, 1) == FORMAT_ERR_SIZE);
  assert(buf[0] == 'x');
  assert(format_int(NULL, 8, 1) == FORMAT_ERR_SIZE);
  assert(format_dec1(NULL, 8, 1) == FORMAT_ERR_SIZE);

  /* Buffer de 1 byte so cabe o '\0' */

  assert(format_int(buf, 1, 0) == FORMAT_ERR_SIZE);
  assert(buf[0] == '\0');

  printf("test_buffer_limits: OK\n");
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int main(void)
{
  test_int();
  test_dec1();
  test_buffer_limits();

  printf("Todos os testes de format passaram!\n");

  return 0;
}
