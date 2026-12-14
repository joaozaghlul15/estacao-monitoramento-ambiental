#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "heat_index.h"

/* Valores de referencia calculados com a equacao da NOAA em ponto
 * flutuante. Tolerancia de 0,05 grau C. */

static void check(int32_t temp, uint32_t hum, int32_t expected)
{
  int32_t got = heat_index_c_x100(temp, hum);

  assert(got >= expected - 5 && got <= expected + 5);
}

int main(void)
{
  check(2000, 5000, 1936);  /* formula simples */
  check(3000, 7000, 3504);  /* Rothfusz */
  check(3222, 7000, 4106);  /* tabela NOAA: 90 F e 70 % = 106 F */
  check(3500, 6000, 4505);
  check(3500, 1000, 3192);  /* ajuste de ar seco */
  check(2800, 9000, 3400);  /* ajuste de ar umido */

  /* Entradas fora da faixa sao limitadas. */

  assert(heat_index_c_x100(9000, 20000) == heat_index_c_x100(6000, 10000));

  printf("test_heat_index: OK\n");
  return 0;
}
