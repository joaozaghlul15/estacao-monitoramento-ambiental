/*
    * Codigo de inicialização do firmware
    *
    * Primerio codigo que e executado depois do reset, antes da main()
    * Ele existe porque o linker script (stm32f411-flash.ld) organizou a memoria
    * de um jeito especifico, e este arquivo "desfaz" essa organizacao para que
    * o programa em C possa funcionar. Os dois arquivos formam um contrato:
    * mudar um nome em um sem mudar no outro quebra o firmware.
    *
    * O que acontece ao iniciar a placa: 
    *   A cpu le a palavra em 0x08000000 e carrega na pilha.
    *   A CPU le a palavra em 0x08000004 e a carrega em PC, e o endereco de reset_handler.
    *   reset_handler copia .dta da FLASH para SRAM, zera .bss e so entao chama a main().
    * 
    * Contrato entre startup.c e o linker script:
    *
    *   startup.c                          stm32f411-flash.ld
    *   ---------------------------------  ----------------------------------
    *   vectors[] na secao ".isr_vectors"  KEEP(*(.isr_vectors)), primeira
    *                                      secao: fica em 0x08000000
    *   &_estack (topo da pilha)           _estack = ORIGIN(SRAM)+LENGTH(SRAM)
    *   reset_handler                      ENTRY(reset_handler)
    *   _sdata, _edata                     limites de .data na SRAM
    *   _la_data                           LOADADDR(.data): .data na FLASH
    *   _sbss, _ebss                       limites de .bss na SRAM
*/


/* include files */

#include <stdint.h>


/*Definicao do Pre-Processador*/

extern uint32_t _estack;
#define INICIO_PILHA ((uint32_t) &_estack)

/* Funcao (main.c). */

int main(void);

/* Simbologia criada pelo Linker Script:
    
    *   _sdata, _edata : regiao de .data na SRAM (destino da copia)
    *   _la_data : onde o valor de origem do .data se encontra na FLASH
    *   _sbss, _ebss : regiao de .bss na SRAM 
*/

extern uint32_t _sdata; /* Inicio da secao .data */
extern uint32_t _edata; /* Fim da secao .data */
extern uint32_t _la_data; /* Origem da secao .data na FALSH */

extern uint32_t _sbss; /* Inicio da secao .bss */
extern uint32_t _ebss; /* Fim da secao .bss  */

/* Handlers de exeção */

void reset_handler          (void);

void nmi_handler            (void)
    __attribute__((weak, alias("default_handler"))); 

void hardfault_handler      (void) 
    __attribute__((weak, alias("default_handler"))); 

void violacaopm_handler     (void) 
    __attribute__((weak, alias("default_handler"))); 

void ebarramento_handler    (void) 
    __attribute__((weak, alias("default_handler"))); 

void usageFault_handler     (void) 
    __attribute__((weak, alias("default_handler"))); 

void call_super_handler     (void) 
    __attribute__((weak, alias("default_handler"))); 

void depuracao_handler      (void) 
    __attribute__((weak, alias("default_handler"))); 

void change_context_handler (void) 
    __attribute__((weak, alias("default_handler"))); 

void timenucleo_handler     (void) 
    __attribute__((weak, alias("default_handler"))); 


/* Tabela de Vetores */

const uint32_t vectors[] __attribute__((section(".isr_vectors"))) =
{
    INICIO_PILHA,

    (uint32_t)reset_handler,
    (uint32_t)nmi_handler,
    (uint32_t)hardfault_handler,
    (uint32_t)violacaopm_handler,
    (uint32_t)ebarramento_handler,
    (uint32_t)usageFault_handler,
    0,
    0,
    0,
    0,
    (uint32_t)call_super_handler,
    (uint32_t)depuracao_handler,
    0,
    (uint32_t)change_context_handler,
    (uint32_t)timenucleo_handler,
};

/* Public Functions 
    * Primeira funcao executada: o hardware salta para ela depois do reset.
    *O C "normal" assume duas coisas que nao sao verdade logo apos o reset:
    *que as variaveis globais ja possuem seu valor inicial, e que as sem valor valem
    *zero.
*/

void reset_handler(void)
{
    uint32_t indice;
    uint32_t tamanho_bytes;
    uint8_t *ptr_destino;
    uint8_t *ptr_origem;

    /* Variaveis Inicializadas */

    tamanho_bytes = (uint32_t)&_edata - (uint32_t)&_sdata;
    ptr_destino = (uint8_t *)&_sdata;
    ptr_origem = (uint8_t *)&_la_data;

    for (indice = 0; indice < tamanho_bytes; indice++)
    {
        *ptr_destino++ = *ptr_origem++;
    }

    /* Variaveis sem Valor */

    tamanho_bytes = (uint32_t)&_ebss - (uint32_t)&_sbss;
    ptr_destino = (uint8_t *)&_sbss;

    for (indice = 0; indice < tamanho_bytes; indice++)
    {
        *ptr_destino++ = 0;
    }

    main();
};

/* Default Handler :
    *Destino de toda excecao sem tratador proprio 
*/

void default_handler(void)
{
    while (1)
    {
        
    }
    
}