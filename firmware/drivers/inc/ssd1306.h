/****************************************************************************
 * drivers/inc/ssd1306.h
 *
 *   Driver do display OLED SSD1306 de 128x64 ligado ao I2C1 no endereco
 *   0x3C. Como o BME280, so conhece o barramento abstrato da HAL
 *   (i2c_bus.h): na placa fala com o display e nos testes do PC com o
 *   barramento falso (tests/mock_i2c_bus.c).
 *
 *   Todo desenho e feito num framebuffer de 1024 bytes na SRAM, com o
 *   mesmo formato da memoria do display: 8 paginas de 8 linhas, cada byte
 *   e uma coluna de 8 pixels de uma pagina (bit 0 em cima). Desenhar nao
 *   usa o I2C; so ssd1306_update() manda o framebuffer inteiro para o
 *   display. Assim a tela e montada sem piscar e o barramento e usado uma
 *   vez por atualizacao.
 *
 *   Texto: fonte 5x7 (ssd1306_font.h), 6 pixels por caractere com o
 *   espaco, uma linha de texto por pagina: 21 colunas x 8 linhas.
 *
 ****************************************************************************/

#ifndef __DRIVERS_INC_SSD1306_H
#define __DRIVERS_INC_SSD1306_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Codigos de retorno (negativos = erro). De -1 a -4 sao os codigos do
 * barramento (I2C_BUS_ERR_*), repassados sem mudanca; os do proprio
 * driver comecam em -20 (os do BME280 ficam em -10). */

#define SSD1306_OK               0
#define SSD1306_ERR_NOT_INIT   -20  /* ssd1306_update() antes do init */

/* Geometria do display */

#define SSD1306_WIDTH          128
#define SSD1306_HEIGHT          64
#define SSD1306_PAGES          (SSD1306_HEIGHT / 8)
#define SSD1306_FB_SIZE        (SSD1306_WIDTH * SSD1306_PAGES)   /* 1024 */

/* Texto com a fonte 5x7 */

#define SSD1306_TEXT_COLS      (SSD1306_WIDTH / 6)               /* 21 */
#define SSD1306_TEXT_ROWS      SSD1306_PAGES                     /* 8 */

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/****************************************************************************
 * Name: ssd1306_init
 *
 * Description:
 *   Manda a sequencia de inicializacao (display desligado, multiplex de
 *   64 linhas, bomba de carga interna ligada, enderecamento horizontal,
 *   imagem nao espelhada, contraste), apaga o framebuffer, envia a tela
 *   apagada e so entao liga o display, para nao aparecer o lixo que a
 *   memoria do display tem ao ligar. Cursor em (0, 0).
 *   Deve ser chamada depois de i2c_bus_init(). Pode ser chamada de novo
 *   para recuperar o display.
 *
 * Input Parameters:
 *   Nenhum.
 *
 * Returned Value:
 *   SSD1306_OK ou um codigo do barramento I2C_BUS_ERR_* (por exemplo
 *   I2C_BUS_ERR_NACK se o display nao estiver ligado).
 *
 ****************************************************************************/

int ssd1306_init(void);

/****************************************************************************
 * Name: ssd1306_clear
 *
 * Description:
 *   Apaga o framebuffer e volta o cursor para (0, 0). Nao usa o I2C: a
 *   tela so muda no proximo ssd1306_update().
 *
 * Input Parameters:
 *   Nenhum.
 *
 * Returned Value:
 *   Nenhum.
 *
 ****************************************************************************/

void ssd1306_clear(void);

/****************************************************************************
 * Name: ssd1306_set_pixel
 *
 * Description:
 *   Acende ou apaga um pixel do framebuffer. Coordenadas fora da tela sao
 *   ignoradas.
 *
 * Input Parameters:
 *   x  - coluna, 0 a 127 (0 a esquerda)
 *   y  - linha, 0 a 63 (0 em cima)
 *   on - diferente de 0 acende, 0 apaga
 *
 * Returned Value:
 *   Nenhum.
 *
 ****************************************************************************/

void ssd1306_set_pixel(uint8_t x, uint8_t y, uint8_t on);

/****************************************************************************
 * Name: ssd1306_get_pixel
 *
 * Description:
 *   Le um pixel do framebuffer.
 *
 * Input Parameters:
 *   x - coluna, 0 a 127
 *   y - linha, 0 a 63
 *
 * Returned Value:
 *   1 se aceso, 0 se apagado ou fora da tela.
 *
 ****************************************************************************/

uint8_t ssd1306_get_pixel(uint8_t x, uint8_t y);

/****************************************************************************
 * Name: ssd1306_set_cursor
 *
 * Description:
 *   Posiciona o cursor de texto. O proximo caractere e desenhado a partir
 *   da coluna x da pagina page. Para escrever na coluna de texto c use
 *   x = 6 * c. Valores fora da tela sao limitados a ultima coluna/pagina.
 *
 * Input Parameters:
 *   x    - coluna em pixels, 0 a 127
 *   page - pagina (linha de texto), 0 a 7
 *
 * Returned Value:
 *   Nenhum.
 *
 ****************************************************************************/

void ssd1306_set_cursor(uint8_t x, uint8_t page);

/****************************************************************************
 * Name: ssd1306_putc
 *
 * Description:
 *   Desenha um caractere no cursor (5 colunas da fonte mais 1 coluna
 *   vazia) e avanca o cursor 6 pixels. Se o caractere nao cabe no resto
 *   da linha, passa para o inicio da pagina seguinte; '\n' tambem. Depois
 *   da ultima pagina o texto e descartado (nao volta para o topo, para
 *   nao sobrescrever o que ja esta na tela). Caracteres sem desenho na
 *   fonte saem como '?'.
 *
 * Input Parameters:
 *   c - caractere (ASCII 0x20 a 0x7E, ou SSD1306_DEGREE_CHAR)
 *
 * Returned Value:
 *   Nenhum.
 *
 ****************************************************************************/

void ssd1306_putc(char c);

/****************************************************************************
 * Name: ssd1306_puts
 *
 * Description:
 *   Desenha um texto terminado em '\0' a partir do cursor, caractere por
 *   caractere, com as mesmas regras de ssd1306_putc().
 *
 * Input Parameters:
 *   text - texto (NULL e ignorado)
 *
 * Returned Value:
 *   Nenhum.
 *
 ****************************************************************************/

void ssd1306_puts(const char *text);

/****************************************************************************
 * Name: ssd1306_update
 *
 * Description:
 *   Envia o framebuffer para o display: define a janela inteira (colunas
 *   0 a 127, paginas 0 a 7) e manda uma transacao de dados de 128 bytes
 *   por pagina. Com o enderecamento horizontal o display avanca de
 *   pagina sozinho ao fim de cada uma. Leva cerca de 95 ms a 100 kHz;
 *   chamar so quando a tela mudar.
 *
 * Input Parameters:
 *   Nenhum.
 *
 * Returned Value:
 *   SSD1306_OK, SSD1306_ERR_NOT_INIT ou um codigo do barramento
 *   I2C_BUS_ERR_* (o envio para na primeira falha).
 *
 ****************************************************************************/

int ssd1306_update(void);

/****************************************************************************
 * Name: ssd1306_framebuffer
 *
 * Description:
 *   Da acesso de leitura ao framebuffer, para os testes do PC e para
 *   inspecao no gdb.
 *
 * Input Parameters:
 *   Nenhum.
 *
 * Returned Value:
 *   Ponteiro para os SSD1306_FB_SIZE bytes; o byte da pagina p e coluna x
 *   fica em [p * 128 + x].
 *
 ****************************************************************************/

const uint8_t *ssd1306_framebuffer(void);

/****************************************************************************
 * Name: ssd1306_scala_one
 *
 * Description:
 *   Mostra uma letra ou símbolo na tela, podendo deixar o desenho
 *   com o dobro do tamanho.
 *
 *   Quando o tamanho é 1, o caractere aparece no tamanho normal.
 *   Quando o tamanho é 2, o caractere aparece duas vezes maior.
 *
 * Input Parameters:
 *   c     - letra, número, símbolo ou comando para pular linha.
 *   scala - tamanho do caractere (1 = normal, 2 = dobrado).
 *
 * Returned Value:
 *   Não retorna nenhum valor.
 ****************************************************************************/

 void ssd1306_scala_one(char c, uint8_t scala);

/****************************************************************************
 * Name: ssd1306_scala_all
 *
 * Description:
 *   Mostra um texto na tela, podendo aumentar o tamanho de todas
 *   as letras e símbolos.
 *
 *   Quando o tamanho é 1, o texto aparece no tamanho normal.
 *   Quando o tamanho é 2, todos os caracteres aparecem duas vezes maiores.
 *
 * Input Parameters:
 *   text  - texto que será mostrado na tela. Se estiver vazio ou não
 *           existir (NULL), nada será exibido.
 *   scala - tamanho dos caracteres (1 = normal, 2 = dobrado).
 *
 * Returned Value:
 *   Não retorna nenhum valor.
 ****************************************************************************/

void ssd1306_scala_all(const char *text, uint8_t scala);


#endif /* __DRIVERS_INC_SSD1306_H */
