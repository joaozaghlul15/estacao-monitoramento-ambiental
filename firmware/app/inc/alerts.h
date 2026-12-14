/****************************************************************************
 * app/inc/alerts.h
 *
 *   Regras de alerta: faixa do indice de calor (com histerese), quando tocar
 *   o buzzer e silenciamento. So decide: quem aciona LEDs e buzzer e o app.c.
 *
 ****************************************************************************/

#ifndef __APP_INC_ALERTS_H
#define __APP_INC_ALERTS_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

/****************************************************************************
 * Public Types
 ****************************************************************************/

enum alerts_level_e
{
  ALERTS_NORMAL,
  ALERTS_MODERATE,
  ALERTS_HIGH
};

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/****************************************************************************
 * Name: alerts_init
 *
 * Description:
 *   Volta para a faixa normal, sem silenciamento.
 *
 ****************************************************************************/

void alerts_init(void);

/****************************************************************************
 * Name: alerts_update
 *
 * Description:
 *   Atualiza a faixa e decide se o buzzer deve tocar agora: ao entrar numa
 *   faixa de alerta e depois a cada periodo. Mudar de faixa cancela o
 *   silenciamento.
 *
 * Input Parameters:
 *   heat_c_x100 - indice de calor em centesimos de grau C
 *   now         - millis()
 *
 * Returned Value:
 *   Quantidade de bipes a tocar agora (0, 1 ou 3).
 *
 ****************************************************************************/

uint8_t alerts_update(int32_t heat_c_x100, uint32_t now);

/****************************************************************************
 * Name: alerts_silence
 *
 * Description:
 *   Silencia o buzzer enquanto a faixa atual durar. Na faixa normal nao faz
 *   nada.
 *
 ****************************************************************************/

void alerts_silence(void);

/****************************************************************************
 * Name: alerts_level
 *
 * Returned Value:
 *   Faixa atual.
 *
 ****************************************************************************/

enum alerts_level_e alerts_level(void);

#endif /* __APP_INC_ALERTS_H */
