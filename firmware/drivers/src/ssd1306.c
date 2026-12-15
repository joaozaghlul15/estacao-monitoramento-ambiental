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

void ssd1306_puts_scaled(uint8_t x, uint8_t y, const char *text,
                         uint8_t scale)
{
  const uint8_t *glyph;
  uint32_t cx = x;
  uint32_t col;
  uint32_t row;
  uint32_t dx;
  uint32_t dy;
  uint8_t code;
  uint8_t on;

  if (text == 0)
    {
      return;
    }

  if (scale == 0)
    {
      scale = 1;
    }

  for (; *text != '\0' && cx < SSD1306_WIDTH; text++)
    {
      code = (uint8_t)*text;

      if (code < SSD1306_FONT_FIRST || code > SSD1306_FONT_LAST)
        {
          code = SSD1306_FONT_FALLBACK;
        }

      glyph = g_ssd1306_font[code - SSD1306_FONT_FIRST];

      /* 5 colunas da fonte + 1 de espaco, cada uma com 8 linhas (a de
       * baixo e vazia na fonte), ampliadas scale vezes. */

      for (col = 0; col < SSD1306_FONT_ADVANCE; col++)
        {
          for (row = 0; row < 8; row++)
            {
              on = col < SSD1306_FONT_WIDTH ? (glyph[col] >> row) & 1u : 0;

              for (dx = 0; dx < scale; dx++)
                {
                  for (dy = 0; dy < scale; dy++)
                    {
                      uint32_t px = cx + col * scale + dx;
                      uint32_t py = y + row * scale + dy;

                      if (px < SSD1306_WIDTH && py < SSD1306_HEIGHT)
                        {
                          ssd1306_set_pixel((uint8_t)px, (uint8_t)py, on);
                        }
                    }
                }
            }
        }

      cx += (uint32_t)SSD1306_FONT_ADVANCE * scale;
    }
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
