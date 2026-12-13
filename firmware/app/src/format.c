/****************************************************************************
 * app/src/format.c
 *
 *   Implementacao da conversao de numero para texto (ver format.h).
 *
 *   Ideia: trabalhar com o modulo do numero em uint32_t (assim -2147483648
 *   tambem funciona, ja que +2147483648 nao cabe em int32_t), tirar os
 *   digitos do menos significativo para o mais com % 10 e / 10 num buffer
 *   temporario, e copiar ao contrario para o destino.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stddef.h>
#include <stdint.h>

#include "format.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Digitos de um uint32_t: 4294967295 tem 10. */

#define FORMAT_U32_DIGITS     10

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/* Modulo de um int32_t em uint32_t. Para INT32_MIN, -(value + 1) + 1
 * evita o estouro de -INT32_MIN em int32_t. */

static uint32_t format_abs(int32_t value)
{
  if (value >= 0)
    {
      return (uint32_t)value;
    }

  return (uint32_t)(-(value + 1)) + 1u;
}

/* Escreve sinal, digitos e, se pedido, o separador decimal. Parametros:
 *   neg        - 1 para escrever o '-'
 *   mag        - modulo do numero
 *   min_digits - quantidade minima de digitos (completa com zeros a
 *                esquerda: 5 decimos com 2 digitos vira "05")
 *   sep_pos    - quantos digitos ficam depois do separador (0 = sem
 *                separador)
 * Devolve o comprimento ou FORMAT_ERR_SIZE. O uint32_t e dividido por 10
 * com a instrucao UDIV do Cortex-M4, sem libgcc. */

static int format_write(char *buf, uint32_t size, int neg, uint32_t mag,
                        uint32_t min_digits, uint32_t sep_pos)
{
  char digits[FORMAT_U32_DIGITS];
  uint32_t ndigits = 0;
  uint32_t len;
  uint32_t pos = 0;

  if (buf == NULL)
    {
      return FORMAT_ERR_SIZE;
    }

  do
    {
      digits[ndigits++] = (char)('0' + mag % 10u);
      mag /= 10u;
    }
  while (mag != 0);

  while (ndigits < min_digits)
    {
      digits[ndigits++] = '0';
    }

  len = (neg ? 1u : 0u) + ndigits + (sep_pos ? 1u : 0u);

  if (len + 1u > size)
    {
      if (size > 0)
        {
          buf[0] = '\0';
        }

      return FORMAT_ERR_SIZE;
    }

  if (neg)
    {
      buf[pos++] = '-';
    }

  while (ndigits > 0)
    {
      if (sep_pos != 0 && ndigits == sep_pos)
        {
          buf[pos++] = FORMAT_DEC_SEP;
        }

      buf[pos++] = digits[--ndigits];
    }

  buf[pos] = '\0';
  return (int)len;
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int format_int(char *buf, uint32_t size, int32_t value)
{
  return format_write(buf, size, value < 0, format_abs(value), 1, 0);
}

int format_dec1(char *buf, uint32_t size, int32_t tenths)
{
  /* Pelo menos 2 digitos: o das unidades e o dos decimos. Assim 5 vira
   * "0,5" e -5 vira "-0,5" (o sinal vem do numero inteiro em decimos, e
   * nao da parte inteira, que seria 0). */

  return format_write(buf, size, tenths < 0, format_abs(tenths), 2, 1);
}
