/****************************************************************************
 * drivers/inc/bmp280.h
 *
 *   Driver do sensor BMP280 (temperatura e pressao) da Bosch, ligado ao
 *   I2C1. O driver so conhece o barramento abstrato da HAL (i2c_bus.h): na
 *   placa fala com o sensor de verdade e nos testes do PC com o barramento
 *   falso (tests/mock_i2c_bus.c).
 *
 *   A compensacao e a oficial do datasheet da Bosch (BST-BMP280-DS001,
 *   secao 4.2.3) na versao com inteiros de 32 bits: nao usa float nem
 *   divisao de 64 bits, que exigiriam a libgcc (o firmware liga com
 *   -nostdlib).
 *
 *   O BMP280 e o irmao do BME280 sem o sensor de umidade: o registrador de
 *   identificacao (0xD0) devolve 0x58, e a leitura de dados tem 6 bytes
 *   (pressao e temperatura), nao 8.
 *
 ****************************************************************************/

#ifndef __DRIVERS_INC_BMP280_H
#define __DRIVERS_INC_BMP280_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Codigos de retorno (negativos = erro). De -1 a -4 sao os codigos do
 * barramento (I2C_BUS_ERR_*), repassados sem mudanca; os do proprio
 * driver comecam em -10 para nao se confundirem com eles. */

#define BMP280_OK                0
#define BMP280_ERR_NOT_FOUND   -10  /* ninguem respondeu em 0x76 nem 0x77 */
#define BMP280_ERR_CHIP_ID     -11  /* respondeu, mas o ID nao e 0x58 */
#define BMP280_ERR_NOT_INIT    -12  /* bmp280_read() antes do init */
#define BMP280_ERR_NO_DATA     -13  /* ainda nao ha medicao pronta */
#define BMP280_ERR_RESET       -14  /* soft reset nao terminou */
#define BMP280_ERR_PARAM       -15  /* argumento invalido (ex.: sample NULL) */

/* Valor do registrador id (0xD0) de um BMP280. O BME280, que tem tambem
 * umidade, devolve 0x60. */

#define BMP280_CHIP_ID          0x58

/****************************************************************************
 * Public Types
 ****************************************************************************/

/* Uma amostra ja compensada, so com inteiros. */

struct bmp280_sample
{
  int32_t  temp_c_x100;   /* temperatura em centesimos de grau C (2508 = 25,08 C) */
  uint32_t press_pa;      /* pressao em Pa (100656 = 1006,56 hPa) */
};

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/****************************************************************************
 * Name: bmp280_init
 *
 * Description:
 *   Procura o sensor em 0x76 e depois em 0x77, confere o chip ID (0x58),
 *   espera a copia da calibracao da NVM terminar, le os coeficientes de
 *   calibracao de temperatura e pressao e configura a medicao:
 *   temperatura e pressao com sobreamostragem x1, filtro desligado e modo
 *   normal com uma medicao a cada 1 s (ctrl_meas e config). Nao espera a
 *   primeira medicao: ela fica pronta uns 10 ms depois.
 *   Deve ser chamada depois de i2c_bus_init().
 *
 * Input Parameters:
 *   Nenhum.
 *
 * Returned Value:
 *   BMP280_OK, um codigo BMP280_ERR_* ou um codigo do barramento
 *   I2C_BUS_ERR_*.
 *
 ****************************************************************************/

int bmp280_init(void);

/****************************************************************************
 * Name: bmp280_reconfigure
 *
 * Description:
 *   Recomeca o sensor do zero: soft reset (0xB6 em 0xE0), espera a copia
 *   da calibracao terminar (bit im_update do status) e repete tudo o que
 *   bmp280_init() faz. Usada no pedido de reconfiguracao do botao 2 e na
 *   recuperacao de falha. Nao usa delay(): a espera e um numero limitado
 *   de leituras do status, cada uma leva cerca de 0,3 ms a 100 kHz.
 *
 * Input Parameters:
 *   Nenhum.
 *
 * Returned Value:
 *   BMP280_OK, um codigo BMP280_ERR_* ou um codigo do barramento
 *   I2C_BUS_ERR_*.
 *
 ****************************************************************************/

int bmp280_reconfigure(void);

/****************************************************************************
 * Name: bmp280_read
 *
 * Description:
 *   Le os 6 bytes de dados (0xF7 a 0xFC) de uma vez, para que pressao e
 *   temperatura sejam da mesma medicao, monta os valores brutos (20 bits
 *   cada) e aplica a compensacao da Bosch. Em caso de erro a amostra nao
 *   e alterada.
 *
 * Input Parameters:
 *   sample - destino da amostra compensada (nao pode ser NULL)
 *
 * Returned Value:
 *   BMP280_OK, BMP280_ERR_PARAM (sample NULL), BMP280_ERR_NOT_INIT,
 *   BMP280_ERR_NO_DATA (o sensor ainda nao terminou a primeira medicao) ou
 *   um codigo do barramento I2C_BUS_ERR_*.
 *
 ****************************************************************************/

int bmp280_read(struct bmp280_sample *sample);

#endif /* __DRIVERS_INC_BMP280_H */
