/****************************************************************************
 * app/inc/ui.h
 *
 *   Telas do OLED da Estacao de Monitoramento Ambiental. Cada funcao
 *   desenha a tela inteira no framebuffer e a envia ao display.
 *
 * Returned Value (todas):
 *   SSD1306_OK ou um codigo de erro do driver do display.
 *
 ****************************************************************************/

#ifndef __APP_INC_UI_H
#define __APP_INC_UI_H

#include <stdint.h>

#include "alerts.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define UI_SCREEN_MEASUREMENTS  0U
#define UI_SCREEN_STATUS        1U
#define UI_SCREEN_COUNT         2U

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/* Temperatura e umidade (centesimos), pressao (Pa) e indice de calor
 * (centesimos de grau C). */

int ui_show_measurements(int32_t temp_c_x100, uint32_t hum_x100,
                         uint32_t press_pa, int32_t heat_c_x100);

/* Faixa de alerta atual. */

int ui_show_status(enum alerts_level_e level);

/* Aguardando a primeira leitura valida. */

int ui_show_waiting(void);

/* Reconfigurando o sensor (botao 2 longo). */

int ui_show_reconfig(void);

/* Falha do sensor, com o codigo de erro. */

int ui_show_error(int code);

/* Lembrete "Beba Agua!" em letras grandes, ocupando a tela inteira:
 * "Beba" em cima e "Agua!" embaixo, com o acento do A desenhado a mao
 * (a fonte so tem ASCII). Mostrada sempre que o buzzer toca. */

int ui_show_drink_water(void);

#endif /* __APP_INC_UI_H */
