/**
 * @file stm32f411-flash.ld
 * @brief Linker script do STM32F411CEU6 (execucao a partir da Flash).
 */

/* Ponto de entrada, usado pelo depurador. */

ENTRY(reset_handler)

/* Mapa de Memoria */

MEMORY
{
    FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 512K
    SRAM (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}

/* Pilha : cresce para baixo*/

_estack = ORIGIN(SRAM) + LENGTH(SRAM);

/* Reserva Minima da pilha. */

_min_stack_size = 0x1000;


/* SECTIONS: Posiciona vetores, codigo e constantes*/

SECTIONS 
{
    /* Tabela de Vetores*/
    .isr_vectors :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vectors))
        . = ALIGN(4);
    } > FLASH

    /* Codigo*/

    .text : 
    {
        . = ALIGN(4);
        *(.text*)
        . = ALIGN(4);
    } > FLASH

    /* Contantes de leitura */

    .rodata :
    {
        . = ALIGN(4);
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    /* Endereco na Flash de onde o startup copia os valores iniciais. */

    _la_data = LOADADDR(.data);

    /*Variaveis Inicializadas: executa na SRAM e guarda na FLASH */

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > SRAM AT> FLASH

    /* Variaveis zeradas: ocupam apenas a SRAM */

    .bss : 
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > SRAM
}

/* Falha na ligacao se .data e .bss nao deixarem espaco para a pilha. */

ASSERT(_ebss + _min_stack_size <= _estack,
        "Erro : SRAM insuficiente para .data, .bss e a pilha minima.")