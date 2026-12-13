/****************************************************************************
 * app/inc/format.h
 *
 *   Conversao de numero para texto sem libc. O firmware liga com
 *   -nostdlib, entao nao ha printf/sprintf/itoa; estas funcoes cobrem o
 *   que as telas do OLED precisam: inteiros e numeros com uma casa
 *   decimal guardados em decimos (251 -> "25,1").
 *
 *   Nao usam float nem divisao de 64 bits (que exigiriam a libgcc) e nao
 *   dependem de hardware, por isso sao testadas no PC
 *   (tests/test_format.c).
 *
 ****************************************************************************/

#ifndef __APP_INC_FORMAT_H
#define __APP_INC_FORMAT_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Separador decimal das telas (virgula, como no Brasil). */

#define FORMAT_DEC_SEP        ','

/* Tamanho de buffer que sempre basta: "-2147483648" + '\0' = 12, e
 * "-214748364,8" + '\0' = 13. */

#define FORMAT_INT_MAX_LEN    12
#define FORMAT_DEC1_MAX_LEN   13

/* Retorno quando o texto nao cabe no buffer */

#define FORMAT_ERR_SIZE       -1

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/****************************************************************************
 * Name: format_int
 *
 * Description:
 *   Escreve um inteiro com sinal em decimal ("-42", "0", "1013"), com '\0'
 *   no fim. Funciona para todo o int32_t, inclusive INT32_MIN.
 *
 * Input Parameters:
 *   buf   - destino do texto
 *   size  - tamanho de buf em bytes, contando o '\0'
 *   value - numero a converter
 *
 * Returned Value:
 *   Quantidade de caracteres escritos, sem contar o '\0', ou
 *   FORMAT_ERR_SIZE se nao couber (buf fica com texto vazio se size > 0).
 *
 ****************************************************************************/

int format_int(char *buf, uint32_t size, int32_t value);

/****************************************************************************
 * Name: format_dec1
 *
 * Description:
 *   Escreve um numero dado em decimos com uma casa decimal: 251 vira
 *   "25,1", -5 vira "-0,5", 0 vira "0,0". O separador e FORMAT_DEC_SEP.
 *
 * Input Parameters:
 *   buf    - destino do texto
 *   size   - tamanho de buf em bytes, contando o '\0'
 *   tenths - numero em decimos
 *
 * Returned Value:
 *   Quantidade de caracteres escritos, sem contar o '\0', ou
 *   FORMAT_ERR_SIZE se nao couber (buf fica com texto vazio se size > 0).
 *
 ****************************************************************************/

int format_dec1(char *buf, uint32_t size, int32_t tenths);

#endif /* __APP_INC_FORMAT_H */
