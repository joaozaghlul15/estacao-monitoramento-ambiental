/****************************************************************************
 * tests/test_ssd1306.c
 *
 *   Testes do driver do SSD1306 sobre o barramento I2C falso: sequencia de
 *   bytes da inicializacao e da atualizacao, erros de barramento, e o
 *   framebuffer (pixel, caractere, cursor, quebra de linha, fim da tela).
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "ssd1306.h"
#include "ssd1306_font.h"
#include "board.h"
#include "mock_i2c_bus.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Tamanhos das transacoes, em bytes, como saem no log do barramento:
 *   janela   = controle + 21 00 7F + 22 00 07
 *   pagina   = controle 0x40 + 128 bytes
 *   update   = janela + 8 paginas */

#define WINDOW_LEN    7
#define PAGE_LEN      (1 + SSD1306_WIDTH)
#define UPDATE_LEN    (WINDOW_LEN + SSD1306_PAGES * PAGE_LEN)

/****************************************************************************
 * Private Data
 ****************************************************************************/

/* Sequencia de inicializacao esperada (ver ssd1306.c e o datasheet) */

static const uint8_t g_expected_init[] =
{
  0x00,              /* controle: comandos */
  0xAE,              /* display desligado */
  0xD5, 0x80,        /* oscilador */
  0xA8, 0x3F,        /* multiplex de 64 linhas */
  0xD3, 0x00,        /* sem deslocamento */
  0x40,              /* linha inicial 0 */
  0x8D, 0x14,        /* bomba de carga ligada */
  0x20, 0x00,        /* enderecamento horizontal */
  0xA1,              /* espelha colunas */
  0xC8,              /* varre COM de baixo para cima */
  0xDA, 0x12,        /* pinos COM do 128x64 */
  0x81, 0xCF,        /* contraste */
  0xD9, 0xF1,        /* pre-carga */
  0xDB, 0x40,        /* VCOMH */
  0xA4,              /* mostra a RAM */
  0xA6,              /* nao invertido */
  0x2E               /* sem rolagem */
};

static const uint8_t g_expected_window[WINDOW_LEN] =
{
  0x00, 0x21, 0x00, 0x7F, 0x22, 0x00, 0x07
};

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/* Display presente e inicializado, com o log limpo. */

static void setup_display(void)
{
  mock_i2c_bus_reset();
  assert(mock_i2c_bus_add_device(BOARD_I2C_ADDR_SSD1306) == 0);
  assert(ssd1306_init() == SSD1306_OK);
  mock_i2c_bus_log_clear();
}

/* Confere uma atualizacao completa no log a partir de off e devolve o
 * byte em que ela termina. As paginas devem ser iguais ao framebuffer. */

static uint32_t check_update_at(const uint8_t *log, uint32_t off)
{
  const uint8_t *fb = ssd1306_framebuffer();
  uint32_t page;
  uint32_t x;
  uint32_t i;

  for (i = 0; i < WINDOW_LEN; i++)
    {
      assert(log[off + i] == g_expected_window[i]);
    }

  off += WINDOW_LEN;

  for (page = 0; page < SSD1306_PAGES; page++)
    {
      assert(log[off] == 0x40);
      for (x = 0; x < SSD1306_WIDTH; x++)
        {
          assert(log[off + 1 + x] == fb[page * SSD1306_WIDTH + x]);
        }

      off += PAGE_LEN;
    }

  return off;
}

static void assert_glyph_at(uint8_t x, uint8_t page, char c)
{
  const uint8_t *fb = ssd1306_framebuffer();
  const uint8_t *glyph = g_ssd1306_font[(uint8_t)c - SSD1306_FONT_FIRST];
  uint32_t i;

  for (i = 0; i < SSD1306_FONT_WIDTH; i++)
    {
      assert(fb[page * SSD1306_WIDTH + x + i] == glyph[i]);
    }
}

static int fb_is_empty(void)
{
  const uint8_t *fb = ssd1306_framebuffer();
  uint32_t i;

  for (i = 0; i < SSD1306_FB_SIZE; i++)
    {
      if (fb[i] != 0)
        {
          return 0;
        }
    }

  return 1;
}

static void test_init_sequence(void)
{
  const uint8_t *log;
  uint32_t off;
  uint32_t i;

  mock_i2c_bus_reset();
  assert(mock_i2c_bus_add_device(BOARD_I2C_ADDR_SSD1306) == 0);

  /* Desenha algo antes: o init precisa apagar */

  ssd1306_set_pixel(10, 10, 1);

  assert(ssd1306_init() == SSD1306_OK);
  assert(mock_i2c_bus_last_addr() == 0x3C);
  assert(fb_is_empty());

  /* comandos de init, tela apagada (janela + 8 paginas), display ligado:
   * 1 + 1 + 8 + 1 transacoes */

  assert(mock_i2c_bus_write_count() == 11);
  assert(mock_i2c_bus_log_len() ==
         sizeof(g_expected_init) + UPDATE_LEN + 2);

  log = mock_i2c_bus_log();
  for (i = 0; i < sizeof(g_expected_init); i++)
    {
      assert(log[i] == g_expected_init[i]);
    }

  off = check_update_at(log, sizeof(g_expected_init));

  /* So liga o display depois de mandar a tela apagada */

  assert(log[off] == 0x00 && log[off + 1] == 0xAF);

  printf("test_init_sequence: OK\n");
}

static void test_init_errors(void)
{
  /* Sem display no barramento */

  mock_i2c_bus_reset();
  assert(ssd1306_init() == I2C_BUS_ERR_NACK);
  assert(ssd1306_update() == SSD1306_ERR_NOT_INIT);
  assert(mock_i2c_bus_write_count() == 1);

  /* Erro no primeiro acesso: devolvido como veio */

  mock_i2c_bus_reset();
  assert(mock_i2c_bus_add_device(0x3C) == 0);
  mock_i2c_bus_fail_next(I2C_BUS_ERR_TIMEOUT);
  assert(ssd1306_init() == I2C_BUS_ERR_TIMEOUT);
  assert(ssd1306_update() == SSD1306_ERR_NOT_INIT);

  /* Um init bom depois recupera */

  assert(ssd1306_init() == SSD1306_OK);
  assert(ssd1306_update() == SSD1306_OK);

  printf("test_init_errors: OK\n");
}

static void test_pixels(void)
{
  const uint8_t *fb = ssd1306_framebuffer();
  uint32_t writes;

  setup_display();
  writes = mock_i2c_bus_write_count();
  ssd1306_clear();

  /* Canto superior esquerdo: pagina 0, coluna 0, bit 0 */

  ssd1306_set_pixel(0, 0, 1);
  assert(fb[0] == 0x01);

  /* y = 13: pagina 1, bit 5 */

  ssd1306_set_pixel(3, 13, 1);
  assert(fb[1 * 128 + 3] == 0x20);
  assert(ssd1306_get_pixel(3, 13) == 1);
  assert(ssd1306_get_pixel(3, 12) == 0);

  /* Canto inferior direito: pagina 7, coluna 127, bit 7 */

  ssd1306_set_pixel(127, 63, 1);
  assert(fb[7 * 128 + 127] == 0x80);

  /* Apagar mexe so no proprio bit */

  ssd1306_set_pixel(3, 14, 1);
  ssd1306_set_pixel(3, 13, 0);
  assert(fb[1 * 128 + 3] == 0x40);

  /* Fora da tela: ignorado, sem escrever fora do framebuffer */

  ssd1306_set_pixel(128, 0, 1);
  ssd1306_set_pixel(0, 64, 1);
  ssd1306_set_pixel(255, 255, 1);
  assert(ssd1306_get_pixel(128, 0) == 0);
  assert(ssd1306_get_pixel(0, 64) == 0);

  /* Desenhar nao usa o barramento */

  assert(mock_i2c_bus_write_count() == writes);

  ssd1306_clear();
  assert(fb_is_empty());

  printf("test_pixels: OK\n");
}

static void test_chars_and_cursor(void)
{
  const uint8_t *fb = ssd1306_framebuffer();

  setup_display();
  ssd1306_clear();

  /* 'A' no canto, com a coluna de espaco; o proximo vem 6 pixels depois */

  ssd1306_puts("AB");
  assert(fb[0] == 0x7E && fb[1] == 0x11 && fb[4] == 0x7E);
  assert(fb[5] == 0x00);
  assert_glyph_at(6, 0, 'B');

  /* Cursor em pixels e paginas */

  ssd1306_set_cursor(12, 2);
  ssd1306_puts("Hi");
  assert_glyph_at(12, 2, 'H');
  assert_glyph_at(18, 2, 'i');

  /* Coluna de espaco apaga o que havia embaixo */

  ssd1306_set_pixel(35, 24, 1);
  ssd1306_set_cursor(30, 3);
  ssd1306_putc('.');
  assert(ssd1306_get_pixel(35, 24) == 0);

  /* Simbolo de grau e caractere sem desenho */

  ssd1306_set_cursor(0, 4);
  ssd1306_puts("25" SSD1306_DEGREE_STR "C");
  assert_glyph_at(12, 4, (char)SSD1306_DEGREE_CHAR);
  assert_glyph_at(18, 4, 'C');

  ssd1306_set_cursor(0, 5);
  ssd1306_putc((char)0x80);
  ssd1306_putc('\t');
  assert_glyph_at(0, 5, '?');
  assert_glyph_at(6, 5, '?');

  /* Cursor fora da tela e limitado; NULL e ignorado */

  ssd1306_set_cursor(200, 200);
  ssd1306_puts(NULL);

  printf("test_chars_and_cursor: OK\n");
}

static void test_wrap_and_end(void)
{
  const uint8_t *fb = ssd1306_framebuffer();
  uint32_t i;

  setup_display();
  ssd1306_clear();

  /* 21 caracteres cabem na linha; o 22o vai para o inicio da pagina 1 */

  ssd1306_puts("ABCDEFGHIJKLMNOPQRSTU");
  assert_glyph_at(120, 0, 'U');
  ssd1306_putc('V');
  assert_glyph_at(0, 1, 'V');

  /* '\n' volta para a coluna 0 da proxima pagina */

  ssd1306_puts("\nW");
  assert_glyph_at(0, 2, 'W');

  /* Na ultima pagina, o texto que passa do fim e descartado: nao volta
   * para o topo nem escreve fora do framebuffer. */

  ssd1306_clear();
  ssd1306_set_cursor(0, 7);
  ssd1306_puts("0123456789012345678901234567890");
  assert_glyph_at(0, 7, '0');
  assert_glyph_at(120, 7, '0');

  for (i = 0; i < 7 * SSD1306_WIDTH; i++)
    {
      assert(fb[i] == 0);
    }

  ssd1306_puts("\nXYZ");
  for (i = 0; i < SSD1306_WIDTH; i++)
    {
      assert(fb[i] == 0);
    }

  /* Ultimo caractere encostado na borda: a coluna de espaco nao cabe e
   * nao e escrita (x = 123 -> colunas 123 a 127). */

  ssd1306_clear();
  ssd1306_set_cursor(123, 0);
  ssd1306_putc('I');
  assert_glyph_at(123, 0, 'I');
  assert(fb[SSD1306_WIDTH] == 0);   /* pagina 1 intacta */

  printf("test_wrap_and_end: OK\n");
}

static void test_update(void)
{
  const uint8_t *log;

  uint32_t writes;

  setup_display();
  ssd1306_clear();
  ssd1306_set_cursor(0, 3);
  ssd1306_putc('A');
  ssd1306_set_pixel(127, 63, 1);

  writes = mock_i2c_bus_write_count();
  assert(ssd1306_update() == SSD1306_OK);
  assert(mock_i2c_bus_write_count() - writes == 1 + SSD1306_PAGES);
  assert(mock_i2c_bus_log_len() == UPDATE_LEN);

  log = mock_i2c_bus_log();
  assert(check_update_at(log, 0) == UPDATE_LEN);

  /* Pagina 3 comeca com o 'A'; ultimo byte e o pixel do canto */

  assert(log[WINDOW_LEN + 3 * PAGE_LEN + 1] == 0x7E);
  assert(log[UPDATE_LEN - 1] == 0x80);

  /* Erro: para na primeira falha e devolve o codigo */

  mock_i2c_bus_reset();
  assert(mock_i2c_bus_add_device(0x3C) == 0);
  mock_i2c_bus_fail_next(I2C_BUS_ERR_NACK);
  assert(ssd1306_update() == I2C_BUS_ERR_NACK);
  assert(mock_i2c_bus_write_count() == 1);

  /* A proxima atualizacao funciona de novo */

  assert(ssd1306_update() == SSD1306_OK);
  assert(mock_i2c_bus_log_len() == UPDATE_LEN);

  printf("test_update: OK\n");
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/* Texto ampliado: cada pixel da fonte vira um quadrado scale x scale, em
 * qualquer linha (fora do limite de pagina) e cortado na borda. */

static void test_puts_scaled(void)
{
  const uint8_t *a = g_ssd1306_font['A' - SSD1306_FONT_FIRST];
  uint8_t col;
  uint8_t row;
  uint8_t dx;
  uint8_t dy;
  uint32_t writes = mock_i2c_bus_write_count();

  ssd1306_clear();

  /* 'A' com escala 3 a partir de (10, 5): 15x21 pixels. */

  ssd1306_puts_scaled(10, 5, "A", 3);

  for (col = 0; col < SSD1306_FONT_ADVANCE; col++)
    {
      for (row = 0; row < 8; row++)
        {
          uint8_t on = col < SSD1306_FONT_WIDTH ? (a[col] >> row) & 1u : 0;

          for (dx = 0; dx < 3; dx++)
            {
              for (dy = 0; dy < 3; dy++)
                {
                  assert(ssd1306_get_pixel(10 + col * 3 + dx,
                                           5 + row * 3 + dy) == on);
                }
            }
        }
    }

  /* Nada fora do retangulo do caractere. */

  assert(ssd1306_get_pixel(9, 5) == 0);
  assert(ssd1306_get_pixel(10, 4) == 0);

  /* Avanco de 6 * scale por caractere; o cursor de texto nao muda. */

  ssd1306_clear();
  ssd1306_puts_scaled(0, 0, "II", 2);
  assert(ssd1306_get_pixel(12 + 2 * 2, 0) == 1);   /* 'I' 2o: coluna 2 */
  assert(ssd1306_get_pixel(2 * 2, 0) == 1);        /* 'I' 1o */

  /* Escala 0 vira 1; NULL e ignorado; texto na borda e cortado. */

  ssd1306_clear();
  ssd1306_puts_scaled(0, 0, "A", 0);
  assert(ssd1306_framebuffer()[1] == a[1]);
  ssd1306_puts_scaled(0, 0, 0, 2);
  ssd1306_puts_scaled(120, 60, "AAAA", 4);         /* nao pode estourar */
  assert(ssd1306_get_pixel(120, 60) == 0);         /* coluna 0, linha 0 */
  assert(ssd1306_get_pixel(124, 60) == 1);         /* coluna 1, linha 0 */
  assert(ssd1306_get_pixel(127, 63) == 1);

  /* Nao usa o barramento. */

  assert(mock_i2c_bus_write_count() == writes);
}

int main(void)
{
  assert(SSD1306_FB_SIZE == 1024);
  assert(SSD1306_TEXT_COLS == 21);

  test_init_errors();
  test_init_sequence();
  test_pixels();
  test_chars_and_cursor();
  test_wrap_and_end();
  test_update();
  test_puts_scaled();

  printf("Todos os testes do SSD1306 passaram!\n");

  return 0;
}
