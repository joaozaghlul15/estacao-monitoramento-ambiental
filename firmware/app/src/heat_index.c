/****************************************************************************
 * app/src/heat_index.c
 *
 *   Indice de calor em ponto fixo. Temperatura (em F) e umidade sao usadas
 *   em Q10 (valor * 1024) e os coeficientes em Q32. Ha multiplicacoes de
 *   64 bits, mas nenhuma divisao de 64 bits (que exigiria a libgcc).
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "heat_index.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define Q10(x)        ((int32_t)((x) * 1024))
#define Q32(x)        ((int64_t)((x) * 4294967296.0))

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/* Raiz quadrada inteira, bit a bit. */

static uint32_t heat_isqrt(uint32_t x)
{
  uint32_t root = 0;
  uint32_t bit = 1u << 30;

  while (bit != 0)
    {
      if (x >= root + bit)
        {
          x -= root + bit;
          root = (root >> 1) + bit;
        }
      else
        {
          root >>= 1;
        }

      bit >>= 2;
    }

  return root;
}

/* Equacao de Rothfusz. t em F (Q10), r em % (Q10), resultado em F (Q10). */

static int32_t heat_rothfusz(int32_t t, int32_t r)
{
  int64_t t2 = ((int64_t)t * t) >> 10;
  int64_t r2 = ((int64_t)r * r) >> 10;
  int64_t sum;

  sum  = Q32(-42.379) * 1024;
  sum += Q32(2.04901523) * t;
  sum += Q32(10.14333127) * r;
  sum += Q32(-0.22475541) * (((int64_t)t * r) >> 10);
  sum += Q32(-0.00683783) * t2;
  sum += Q32(-0.05481717) * r2;
  sum += Q32(0.00122874) * ((t2 * r) >> 10);
  sum += Q32(0.00085282) * ((r2 * t) >> 10);
  sum += Q32(-0.00000199) * ((t2 * r2) >> 10);

  return (int32_t)(sum >> 32);
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int32_t heat_index_c_x100(int32_t temp_c_x100, uint32_t hum_x100)
{
  int32_t t;
  int32_t r;
  int32_t hi;

  if (temp_c_x100 < -4000)
    {
      temp_c_x100 = -4000;
    }
  else if (temp_c_x100 > 6000)
    {
      temp_c_x100 = 6000;
    }

  if (hum_x100 > 10000)
    {
      hum_x100 = 10000;
    }

  t = temp_c_x100 * 9216 / 500 + Q10(32);
  r = (int32_t)hum_x100 * 1024 / 100;

  /* Formula simples da NOAA; vale quando a media com t fica abaixo de 80 F */

  hi = (t * 1100 - Q10(10300) + r * 47) / 1000;

  if ((hi + t) / 2 >= Q10(80))
    {
      hi = heat_rothfusz(t, r);

      if (r < Q10(13) && t >= Q10(80) && t <= Q10(112))
        {
          /* Ajuste para ar muito seco */

          int32_t dist = t > Q10(95) ? t - Q10(95) : Q10(95) - t;
          uint32_t ratio_q20 = (uint32_t)(Q10(17) - dist) * 1024u / 17u;

          hi -= (((Q10(13) - r) / 4) * (int32_t)heat_isqrt(ratio_q20)) >> 10;
        }
      else if (r > Q10(85) && t >= Q10(80) && t <= Q10(87))
        {
          /* Ajuste para ar muito umido */

          hi += (r - Q10(85)) * (Q10(87) - t) / Q10(50);
        }
    }

  return (hi - Q10(32)) * 500 / 9216;
}
