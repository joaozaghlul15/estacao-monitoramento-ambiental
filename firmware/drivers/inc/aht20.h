/****************************************************************************
 * drivers/inc/aht20.h
 *
 *   Driver do sensor AHT20 (temperatura e umidade) da ASAIR, ligado ao I2C1
 *   no endereco 0x38. Como os outros drivers, so conhece o barramento
 *   abstrato da HAL (i2c_bus.h): na placa fala com o sensor de verdade e
 *   nos testes do PC com o barramento falso (tests/mock_i2c_bus.c).
 *
 *   O AHT20 nao tem registradores: e um dispositivo baseado em comandos.
 *   0xBE 0x08 0x00 inicializa/calibra; 0xAC 0x33 0x00 dispara uma medicao
 *   (resultado pronto 80 ms depois); a leitura seguinte devolve 6 bytes
 *   (status + 5 dados: umidade em 20 bits e temperatura em 20 bits).
 *
 ****************************************************************************/

#ifndef __DRIVERS_INC_AHT20_H
#define __DRIVERS_INC_AHT20_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Codigos de retorno (negativos = erro). De -1 a -4 sao os codigos do
 * barramento (I2C_BUS_ERR_*); os do driver comecam em -20 (os do BMP280
 * ficam em -10). */

#define AHT20_OK                0
#define AHT20_ERR_NOT_FOUND   -20  /* ninguem respondeu em 0x38 */
#define AHT20_ERR_NOT_INIT    -21  /* aht20_read() antes do init */
#define AHT20_ERR_BUSY        -22  /* sensor ainda calibrando ou medindo */
#define AHT20_ERR_PARAM       -23  /* argumento invalido */

/* Endereco I2C fixo do AHT20/AHT10. */

#define AHT20_I2C_ADDR         0x38

/****************************************************************************
 * Public Types
 ****************************************************************************/

/* Uma amostra ja compensada, so com inteiros. */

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
 *   Procura o sensor em 0x38 (endereco fixo), le o status e, se ainda nao
 *   estiver calibrado, manda o comando de inicializacao (0xBE 0x08 0x00)
 *   e espera a calibracao terminar. Deve ser chamada depois de
 *   i2c_bus_init().
 *
 * Input Parameters:
 *   Nenhum.
 *
 * Returned Value:
 *   AHT20_OK, um codigo AHT20_ERR_* ou um codigo do barramento
 *   I2C_BUS_ERR_*.
 *
 ****************************************************************************/

int aht20_init(void);

/****************************************************************************
 * Name: aht20_read
 *
 * Description:
 *   Dispara uma medicao (0xAC 0x33 0x00), espera o sensor terminar (cerca
 *   de 80 ms), le os 6 bytes de dados (status + 5 dados) e monta os
 *   valores de temperatura e umidade. Em caso de erro a amostra nao e
 *   alterada.
 *
 * Input Parameters:
 *   sample - destino da amostra (nao pode ser NULL)
 *
 * Returned Value:
 *   AHT20_OK, AHT20_ERR_PARAM (sample NULL), AHT20_ERR_NOT_INIT,
 *   AHT20_ERR_BUSY (sensor ainda ocupado) ou um codigo do barramento
 *   I2C_BUS_ERR_*.
 *
 ****************************************************************************/

int aht20_read(struct aht20_sample *sample);

#endif /* __DRIVERS_INC_AHT20_H */
