/****************************************************************************
 * drivers/inc/aht20.h
 *
 *   Driver do sensor AHT20 (temperatura e umidade) ligado ao I2C1 no
 *   endereco 0x38. O AHT20 nao tem registradores: e controlado por comandos.
 *   So conhece o barramento abstrato da HAL (i2c_bus.h).
 *
 *   A medicao leva cerca de 80 ms. Para nao bloquear o loop, o uso normal
 *   e em duas etapas: aht20_start() dispara e, AHT20_MEAS_TIME_MS depois,
 *   aht20_collect() le o resultado. aht20_read() junta as duas com delay()
 *   e serve para testes e para a inicializacao.
 *
 ****************************************************************************/

#ifndef __DRIVERS_INC_AHT20_H
#define __DRIVERS_INC_AHT20_H

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define AHT20_OK                0
#define AHT20_ERR_NOT_FOUND   -20  /* ninguem respondeu em 0x38 */
#define AHT20_ERR_NOT_INIT    -21  /* uso antes de aht20_init() */
#define AHT20_ERR_BUSY        -22  /* sensor ainda calibrando ou medindo */
#define AHT20_ERR_PARAM       -23  /* argumento invalido */

#define AHT20_I2C_ADDR         0x38

#define AHT20_MEAS_TIME_MS     80U   /* tempo da medicao apos o disparo */
#define AHT20_MEAS_TIMEOUT_MS  200U  /* depois disso, BUSY vira falha */

/****************************************************************************
 * Public Types
 ****************************************************************************/

struct aht20_sample
{
  int32_t  temp_c_x100;   /* temperatura em centesimos de grau C */
  uint32_t hum_x100;      /* umidade relativa em centesimos de % */
};

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/****************************************************************************
 * Name: aht20_init
 *
 * Description:
 *   Le o status e, se o sensor nao estiver calibrado, manda o comando de
 *   inicializacao e espera (com delay(): so para o boot e a recuperacao).
 *   Deve ser chamada depois de i2c_bus_init().
 *
 * Returned Value:
 *   AHT20_OK, AHT20_ERR_NOT_FOUND, AHT20_ERR_BUSY ou um codigo I2C_BUS_ERR_*.
 *
 ****************************************************************************/

int aht20_init(void);

/****************************************************************************
 * Name: aht20_start
 *
 * Description:
 *   Dispara uma medicao e volta na hora, sem esperar.
 *
 * Returned Value:
 *   AHT20_OK, AHT20_ERR_NOT_INIT ou um codigo I2C_BUS_ERR_*.
 *
 ****************************************************************************/

int aht20_start(void);

/****************************************************************************
 * Name: aht20_collect
 *
 * Description:
 *   Le o resultado da medicao disparada por aht20_start(). Faz uma unica
 *   leitura, sem esperar. Em caso de erro a amostra nao e alterada.
 *
 * Input Parameters:
 *   sample - destino da amostra (nao pode ser NULL)
 *
 * Returned Value:
 *   AHT20_OK, AHT20_ERR_BUSY (ainda medindo: tentar de novo depois),
 *   AHT20_ERR_PARAM, AHT20_ERR_NOT_INIT ou um codigo I2C_BUS_ERR_*.
 *
 ****************************************************************************/

int aht20_collect(struct aht20_sample *sample);

/****************************************************************************
 * Name: aht20_read
 *
 * Description:
 *   aht20_start() + delay() + aht20_collect(). Bloqueia por cerca de 80 ms:
 *   nao usar no loop da aplicacao.
 *
 * Input Parameters:
 *   sample - destino da amostra (nao pode ser NULL)
 *
 * Returned Value:
 *   Os mesmos de aht20_collect().
 *
 ****************************************************************************/

int aht20_read(struct aht20_sample *sample);

#endif /* __DRIVERS_INC_AHT20_H */
