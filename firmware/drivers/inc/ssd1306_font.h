/****************************************************************************
 * drivers/inc/ssd1306_font.h
 *
 *   Fonte 5x7 do display SSD1306. Cada caractere ocupa 5 colunas de 8
 *   pixels; cada coluna e um byte com o pixel de cima no bit 0, o mesmo
 *   formato de uma pagina da GDDRAM do SSD1306, entao o desenho e uma
 *   copia direta de 5 bytes para o framebuffer. A linha de baixo (bit 7)
 *   fica livre e serve de espaco entre linhas de texto.
 *
 *   A tabela e const: o linker a coloca em .rodata, na Flash, e ela nao
 *   ocupa SRAM.
 *
 ****************************************************************************/

#ifndef __DRIVERS_INC_SSD1306_FONT_H
#define __DRIVERS_INC_SSD1306_FONT_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define SSD1306_FONT_WIDTH    5     /* colunas de cada caractere */
#define SSD1306_FONT_SPACING  1     /* coluna vazia depois de cada um */
#define SSD1306_FONT_ADVANCE  (SSD1306_FONT_WIDTH + SSD1306_FONT_SPACING)

/* Faixa coberta: ASCII imprimivel (0x20 a 0x7E) mais o simbolo de grau na
 * posicao 0x7F (DEL nao tem uso em texto). Fora da faixa o driver desenha
 * SSD1306_FONT_FALLBACK. */

#define SSD1306_FONT_FIRST    0x20
#define SSD1306_FONT_LAST     0x7F
#define SSD1306_FONT_COUNT    (SSD1306_FONT_LAST - SSD1306_FONT_FIRST + 1)
#define SSD1306_FONT_FALLBACK '?'

/* Simbolo de grau, para escrever "25,1" SSD1306_DEGREE_STR "C". */

#define SSD1306_DEGREE_CHAR   0x7F
#define SSD1306_DEGREE_STR    "\x7F"

/****************************************************************************
 * Public Data
 ****************************************************************************/

/* g_ssd1306_font[c - SSD1306_FONT_FIRST] sao as 5 colunas do caractere c. */

extern const uint8_t g_ssd1306_font[SSD1306_FONT_COUNT][SSD1306_FONT_WIDTH];

#endif /* __DRIVERS_INC_SSD1306_FONT_H */
