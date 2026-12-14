/****************************************************************************
 * drivers/src/ssd1306.c
 *
 *   Implementacao do driver do SSD1306 (ver ssd1306.h). Comandos e
 *   protocolo I2C seguem o datasheet da Solomon Systech (SSD1306 Rev 1.1):
 *   secao 8.1.5 (byte de controle no I2C), secao 9 (tabela de comandos) e
 *   a nota de aplicacao da bomba de carga (comando 0x8D).
 *
 *   No I2C cada transacao comeca com um byte de controle:
 *     0x00 (Co = 0, D/C# = 0): todos os bytes seguintes sao comandos;
 *     0x40 (Co = 0, D/C# = 1): todos os bytes seguintes sao dados da
 *                               memoria (GDDRAM).
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stddef.h>

#include "ssd1306.h"
#include "ssd1306_font.h"
#include "board.h"
#include "i2c_bus.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Bytes de controle */

#define SSD1306_CTRL_CMD            0x00
#define SSD1306_CTRL_DATA           0x40

/* Comandos usados (datasheet, secao 9) */

#define SSD1306_CMD_DISPLAY_OFF     0xAE
#define SSD1306_CMD_DISPLAY_ON      0xAF
#define SSD1306_CMD_SET_CLOCK_DIV   0xD5  /* + 1 byte */
#define SSD1306_CMD_SET_MUX_RATIO   0xA8  /* + 1 byte */
#define SSD1306_CMD_SET_OFFSET      0xD3  /* + 1 byte */
#define SSD1306_CMD_SET_START_LINE  0x40  /* | linha (0 a 63) */
#define SSD1306_CMD_CHARGE_PUMP     0x8D  /* + 1 byte */
#define SSD1306_CMD_MEMORY_MODE     0x20  /* + 1 byte */
#define SSD1306_CMD_SEG_REMAP       0xA1  /* coluna 127 no SEG0 */
#define SSD1306_CMD_COM_SCAN_DEC    0xC8  /* varre COM63 -> COM0 */
#define SSD1306_CMD_SET_COM_PINS    0xDA  /* + 1 byte */
#define SSD1306_CMD_SET_CONTRAST    0x81  /* + 1 byte */
#define SSD1306_CMD_SET_PRECHARGE   0xD9  /* + 1 byte */
#define SSD1306_CMD_SET_VCOMH       0xDB  /* + 1 byte */
#define SSD1306_CMD_RESUME_RAM      0xA4  /* mostra a GDDRAM */
#define SSD1306_CMD_NORMAL          0xA6  /* 1 = pixel aceso */
#define SSD1306_CMD_SCROLL_OFF      0x2E
#define SSD1306_CMD_COLUMN_ADDR     0x21  /* + inicio, fim */
#define SSD1306_CMD_PAGE_ADDR       0x22  /* + inicio, fim */

/* Valores dos comandos com argumento */

#define SSD1306_CLOCK_DIV_DEFAULT   0x80  /* valor de reset do oscilador */
#define SSD1306_CHARGE_PUMP_ON      0x14  /* modulos sem VCC externo */
#define SSD1306_MEMORY_HORIZONTAL   0x00  /* avanca coluna, depois pagina */
#define SSD1306_COM_PINS_ALT        0x12  /* ligacao dos COM do 128x64 */
#define SSD1306_CONTRAST            0xCF
#define SSD1306_PRECHARGE           0xF1  /* fase 1 = 1, fase 2 = 15 */
#define SSD1306_VCOMH               0x40

/****************************************************************************
 * Private Data
 ****************************************************************************/

/* Sequencia de inicializacao, enviada numa unica transacao de comandos.
 * Fica na Flash (const). O display so e ligado depois de a memoria ser
 * apagada, em ssd1306_init(). */

static const uint8_t g_ssd1306_init_cmds[] =
{
  SSD1306_CTRL_CMD,
  SSD1306_CMD_DISPLAY_OFF,
  SSD1306_CMD_SET_CLOCK_DIV,  SSD1306_CLOCK_DIV_DEFAULT,
  SSD1306_CMD_SET_MUX_RATIO,  SSD1306_HEIGHT - 1,
  SSD1306_CMD_SET_OFFSET,     0x00,
  SSD1306_CMD_SET_START_LINE | 0x00,
  SSD1306_CMD_CHARGE_PUMP,    SSD1306_CHARGE_PUMP_ON,
  SSD1306_CMD_MEMORY_MODE,    SSD1306_MEMORY_HORIZONTAL,
  SSD1306_CMD_SEG_REMAP,
  SSD1306_CMD_COM_SCAN_DEC,
  SSD1306_CMD_SET_COM_PINS,   SSD1306_COM_PINS_ALT,
  SSD1306_CMD_SET_CONTRAST,   SSD1306_CONTRAST,
  SSD1306_CMD_SET_PRECHARGE,  SSD1306_PRECHARGE,
  SSD1306_CMD_SET_VCOMH,      SSD1306_VCOMH,
  SSD1306_CMD_RESUME_RAM,
  SSD1306_CMD_NORMAL,
  SSD1306_CMD_SCROLL_OFF
};

/* Janela de escrita = tela inteira. Repetida antes de cada atualizacao
 * para que o ponteiro de escrita do display volte para (0, 0) mesmo que
 * uma atualizacao anterior tenha sido interrompida no meio. */

static const uint8_t g_ssd1306_window_cmds[] =
{
  SSD1306_CTRL_CMD,
  SSD1306_CMD_COLUMN_ADDR, 0, SSD1306_WIDTH - 1,
  SSD1306_CMD_PAGE_ADDR,   0, SSD1306_PAGES - 1
};

static const uint8_t g_ssd1306_on_cmds[] =
{
  SSD1306_CTRL_CMD,
  SSD1306_CMD_DISPLAY_ON
};

/* Framebuffer: byte [page * 128 + x] = coluna x da pagina page. */

static uint8_t g_ssd1306_fb[SSD1306_FB_SIZE];

static uint8_t g_ssd1306_cur_x;      /* cursor: coluna em pixels */
static uint8_t g_ssd1306_cur_page;   /* cursor: pagina */
static uint8_t g_ssd1306_ready;      /* 1 depois de um init com sucesso */

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/* Manda o framebuffer: janela, depois uma transacao de dados por pagina
 * (byte de controle + 128 bytes). O buffer de 129 bytes fica na pilha e e
 * preenchido por um laco simples, sem memcpy (nao ha libc). */

static int ssd1306_send_fb(void)
{
  uint8_t buf[1 + SSD1306_WIDTH];
  uint32_t page;
  uint32_t x;
  int ret;

  ret = i2c_bus_write(BOARD_I2C_ADDR_SSD1306, g_ssd1306_window_cmds,
                      sizeof(g_ssd1306_window_cmds));
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  buf[0] = SSD1306_CTRL_DATA;

  for (page = 0; page < SSD1306_PAGES; page++)
    {
      for (x = 0; x < SSD1306_WIDTH; x++)
        {
          buf[1 + x] = g_ssd1306_fb[page * SSD1306_WIDTH + x];
        }

      ret = i2c_bus_write(BOARD_I2C_ADDR_SSD1306, buf, sizeof(buf));
      if (ret != I2C_BUS_OK)
        {
          return ret;
        }
    }

  return SSD1306_OK;
}

/* Proxima linha de texto. Depois da ultima pagina o cursor fica em
 * SSD1306_PAGES, o que faz ssd1306_putc() descartar o resto do texto. */

static void ssd1306_newline(void)
{
  g_ssd1306_cur_x = 0;

  if (g_ssd1306_cur_page < SSD1306_PAGES)
    {
      g_ssd1306_cur_page++;
    }
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int ssd1306_init(void)
{
  int ret;

  g_ssd1306_ready = 0;

  ret = i2c_bus_write(BOARD_I2C_ADDR_SSD1306, g_ssd1306_init_cmds,
                      sizeof(g_ssd1306_init_cmds));
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  /* A GDDRAM nao e apagada no reset: manda a tela vazia antes de ligar. */

  ssd1306_clear();

  ret = ssd1306_send_fb();
  if (ret != SSD1306_OK)
    {
      return ret;
    }

  ret = i2c_bus_write(BOARD_I2C_ADDR_SSD1306, g_ssd1306_on_cmds,
                      sizeof(g_ssd1306_on_cmds));
  if (ret != I2C_BUS_OK)
    {
      return ret;
    }

  g_ssd1306_ready = 1;
  return SSD1306_OK;
}

void ssd1306_clear(void)
{
  uint32_t i;

  for (i = 0; i < SSD1306_FB_SIZE; i++)
    {
      g_ssd1306_fb[i] = 0;
    }

  g_ssd1306_cur_x = 0;
  g_ssd1306_cur_page = 0;
}

void ssd1306_set_pixel(uint8_t x, uint8_t y, uint8_t on)
{
  uint8_t *byte;
  uint8_t mask;

  if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT)
    {
      return;
    }

  /* Pagina = y / 8; dentro da pagina, o bit (y % 8) da coluna x. */

  byte = &g_ssd1306_fb[(y / 8) * SSD1306_WIDTH + x];
  mask = (uint8_t)(1u << (y % 8));

  if (on)
    {
      *byte |= mask;
    }
  else
    {
      *byte &= (uint8_t)~mask;
    }
}

uint8_t ssd1306_get_pixel(uint8_t x, uint8_t y)
{
  if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT)
    {
      return 0;
    }

  return (g_ssd1306_fb[(y / 8) * SSD1306_WIDTH + x] >> (y % 8)) & 1u;
}

void ssd1306_set_cursor(uint8_t x, uint8_t page)
{
  g_ssd1306_cur_x = x < SSD1306_WIDTH ? x : SSD1306_WIDTH - 1;
  g_ssd1306_cur_page = page < SSD1306_PAGES ? page : SSD1306_PAGES - 1;
}

void ssd1306_putc(char c)
{
  const uint8_t *glyph;
  uint8_t *dst;
  uint8_t code = (uint8_t)c;
  uint32_t i;

  if (c == '\n')
    {
      ssd1306_newline();
      return;
    }

  /* Nao cabe o caractere inteiro no resto da linha: quebra a linha. */

  if (g_ssd1306_cur_x + SSD1306_FONT_WIDTH > SSD1306_WIDTH)
    {
      ssd1306_newline();
    }

  if (g_ssd1306_cur_page >= SSD1306_PAGES)
    {
      return;
    }

  if (code < SSD1306_FONT_FIRST || code > SSD1306_FONT_LAST)
    {
      code = SSD1306_FONT_FALLBACK;
    }

  glyph = g_ssd1306_font[code - SSD1306_FONT_FIRST];
  dst = &g_ssd1306_fb[g_ssd1306_cur_page * SSD1306_WIDTH + g_ssd1306_cur_x];

  for (i = 0; i < SSD1306_FONT_WIDTH; i++)
    {
      dst[i] = glyph[i];
    }

  /* Coluna de espaco: apaga o que havia, se ainda estiver na tela. */

  if (g_ssd1306_cur_x + SSD1306_FONT_WIDTH < SSD1306_WIDTH)
    {
      dst[SSD1306_FONT_WIDTH] = 0;
    }

  g_ssd1306_cur_x = (uint8_t)(g_ssd1306_cur_x + SSD1306_FONT_ADVANCE);
}

void ssd1306_puts(const char *text)
{
  if (text == NULL)
    {
      return;
    }

  while (*text != '\0')
    {
      ssd1306_putc(*text++);
    }
}

void ssd1306_scala_one(char c, uint8_t scala)
{
  const uint8_t *glyph;                   /* ponteiro para as 5 colunas do glifo */
  uint8_t code = (uint8_t)c;              /* codigo ASCII do caractere */
  uint32_t cx, sx, cy, page;              /* contadores: coluna orig, coluna dobrada, pagina dobrada, pagina final */
  uint32_t gly_px, spc_px, adv_px;        /* larguras em px: glifo, espaco, avanco total */
  uint32_t bits_per_page;                 /* bits originais por pagina depois de ampliados (8/scala) */
  uint8_t out_mask;                       /* mascara com "scala" bits 1 (scala=2 -> 0b11) */

  if (scala == 0U) { return; }            /* scala=0: nada a fazer */

  if (c == '\n')                          /* quebra de linha */
    {
      g_ssd1306_cur_x = 0;                                          /* volta para coluna 0 */
      g_ssd1306_cur_page = (uint8_t)(g_ssd1306_cur_page + scala);   /* desce "scala" paginas */
      return;                                                       /* '\n' nao desenha */
    }

  gly_px = (uint32_t)SSD1306_FONT_WIDTH   * scala;   /* largura do glifo: 5 * scala */
  spc_px = (uint32_t)SSD1306_FONT_SPACING * scala;   /* largura do espaco: 1 * scala */
  adv_px = (uint32_t)SSD1306_FONT_ADVANCE * scala;   /* avanco total: 6 * scala */

  if ((uint32_t)g_ssd1306_cur_x + gly_px + spc_px > SSD1306_WIDTH)   /* nao cabe no resto da linha? */
    {
      g_ssd1306_cur_x = 0;                                          /* quebra: volta para coluna 0 */
      g_ssd1306_cur_page = (uint8_t)(g_ssd1306_cur_page + scala);   /* desce "scala" paginas */
    }

  if ((uint32_t)g_ssd1306_cur_page + scala > SSD1306_PAGES) { return; } /* passou do fim da tela: descarta */

  if (code < SSD1306_FONT_FIRST || code > SSD1306_FONT_LAST)    /* fora da faixa suportada? */
    { code = SSD1306_FONT_FALLBACK; }                            /* usa '?' */

  glyph = g_ssd1306_font[code - SSD1306_FONT_FIRST];   /* indice na tabela de glifos */
  bits_per_page = 8U / scala;                          /* scala=2 -> 4 bits originais por pagina */
  out_mask = (uint8_t)((1U << scala) - 1U);            /* scala=2 -> 0b11 */

  for (cx = 0; cx < SSD1306_FONT_WIDTH; cx++)          /* percorre as 5 colunas originais */
    {
      uint8_t col = glyph[cx];                         /* byte da coluna: bit 0 em cima, bit 7 embaixo */
      for (sx = 0; sx < scala; sx++)                   /* dobra horizontal: repete a coluna "scala" vezes */
        {
          uint32_t out_x = (uint32_t)g_ssd1306_cur_x + cx * scala + sx;   /* x final no framebuffer */
          if (out_x >= SSD1306_WIDTH) { break; }       /* saiu da tela: para */
          for (cy = 0; cy < scala; cy++)               /* cy = qual pagina final (0..scala-1) */
            {
              uint8_t out_byte = 0;                    /* byte da pagina final */
              uint32_t sy;                             /* bit original dentro da pagina */
              for (sy = 0; sy < bits_per_page; sy++)   /* 4 iteracoes para scala=2 */
                {
                  uint32_t src_bit = cy * bits_per_page + sy;   /* qual bit da coluna original (0..7) */
                  if ((col >> src_bit) & 1U)           /* bit original e 1? */
                    { out_byte |= (uint8_t)(out_mask << (sy * scala)); } /* empilha "scala" bits 1 */
                }
              page = (uint32_t)g_ssd1306_cur_page + cy;  /* pagina final no framebuffer */
              if (page < SSD1306_PAGES)
                { g_ssd1306_fb[page * SSD1306_WIDTH + out_x] = out_byte; } /* grava o byte ampliado */
            }
        }
    }

  for (sx = 0; sx < spc_px; sx++)                      /* apaga a coluna de espaco (spc_px = 1*scala) */
    {
      uint32_t out_x = (uint32_t)g_ssd1306_cur_x + gly_px + sx;   /* x do espaco */
      if (out_x >= SSD1306_WIDTH) { break; }           /* saiu da tela: para */
      for (cy = 0; cy < scala; cy++)                   /* nas "scala" paginas do espaco */
        {
          page = (uint32_t)g_ssd1306_cur_page + cy;    /* pagina final */
          if (page < SSD1306_PAGES)
            { g_ssd1306_fb[page * SSD1306_WIDTH + out_x] = 0; }  /* zero = pixel apagado */
        }
    }

  g_ssd1306_cur_x = (uint8_t)((uint32_t)g_ssd1306_cur_x + adv_px);  /* avanca o cursor "advance*scala" px */
}

/* Envoltorio: percorre a string e chama ssd1306_scala_one para cada caractere. */

void ssd1306_scala_all(const char *text, uint8_t scala)
{
  if (text == NULL) { return; }               /* texto NULL: nada a fazer */
  while (*text != '\0')                       /* enquanto houver caractere */
    { ssd1306_scala_one(*text++, scala); }    /* desenha e avanca o ponteiro */
}



int ssd1306_update(void)
{
  if (!g_ssd1306_ready)
    {
      return SSD1306_ERR_NOT_INIT;
    }

  return ssd1306_send_fb();
}

const uint8_t *ssd1306_framebuffer(void)
{
  return g_ssd1306_fb;
}
