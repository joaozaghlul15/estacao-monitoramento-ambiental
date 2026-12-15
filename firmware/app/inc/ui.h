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
 * Pre-processor (telas oled)
 ****************************************************************************/

#define UI_SCREEN_TEMP_HI       0U
#define UI_SCREEN_HUM_PRESS     1U
#define UI_SCREEN_TEMP_HUM      2U
#define UI_SCREEN_MEASUREMENTS  3U
#define UI_SCREEN_STATUS        4U
#define UI_SCREEN_COUNT         5U

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/* Name: ui_imprim_temp_hi
 *
 * Description:
 *   Tela "Temp + IC": temperatura em cima (pagina 1) e indice de calor
 *   embaixo (pagina 5), fonte 2x, centralizado.
 */

int ui_imprim_temp_IC(int32_t temp_c_x100, int32_t heat_c_x100);

/* Name: ui_imprim_hum_press
 *
 * Description:
 *   Tela "Umid + Press": umidade em cima, pressao embaixo, fonte 2x,
 *   centralizado.
 */

int ui_imprim_hum_press(uint32_t hum_x100, uint32_t press_pa);

/* Name: ui_imprim_temp_hum
 *
 * Description:
 *   Tela "Temp + Umid": temperatura em cima, umidade embaixo, fonte 2x,
 *   centralizado.
*/

int ui_imprim_temp_hum(int32_t temp_c_x100, uint32_t hum_x100);

/* Temperatura e umidade (centesimos), pressao (Pa) e indice de calor
 * (centesimos de grau C). */

int ui_show_measurements(int32_t temp_c_x100, uint32_t hum_x100,
                         uint32_t press_pa, int32_t heat_c_x100);

/* Faixa de alerta atual. */

int ui_show_status(enum alerts_level_e level);

/* Aguardando a primeira leitura valida. */

int ui_show_waiting(void);

/*Immprime Bea Agua no oled*/

int ui_show_water_alert(void);

/* Reconfigurando o sensor (botao 2 longo). */

int ui_show_reconfig(void);

/* Falha do sensor, com o codigo de erro. */

int ui_show_mute(void);

int ui_show_error(int code);

#endif /* __APP_INC_UI_H */
