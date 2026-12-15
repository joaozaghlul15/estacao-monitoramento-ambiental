# Makefile - firmware do projeto
#
# Automatiza a compilação, a ligacao e a gravacao do firmware.
# 
# Uso (a partir da pasta firmware/):
#   make                 compila e gera estacao.elf e estacao.bin
#   make flash           compila (se preciso) e grava na placa pelo ST-Link
#   make test            roda os testes no PC (gcc nativo), sem a placa
#   make clean           apaga tudo que foi gerado
#   make -n              mostra os comandos SEM executa-los (dry run)
#
# Requisitos: arm-none-eabi-gcc no PATH e, para gravar, openocd.
#
# Secoes:
#   1. Toolchain
#   2. Diretorios e flags
#   3. Fontes e objetos
#   4. Regras
#   5. Dependencias automaticas de headers
#   6. Limpeza
#   7. Testes no PC
##################################################################################################################################

# 1. Toolchain
#
# Programas guardados em variaveis: trocar de compilador exige mudar uma
# linha so, e quem usa o Makefile pode sobrescrever pela linha de comando
# (por exemplo, make CC=outro-gcc). Usamos "=" porque sao valores constantes.

PROGNAME = estacao

CC = arm-none-eabi-gcc
LD = arm-none-eabi-gcc
CP = arm-none-eabi-objcopy
RM = rm -rf

# Gravacao: o openocd conversa com o ST-Link e com o STM32F4.

OPENOCD = openocd
OCDFLAGS = -f interface/stlink.cfg -f target/stm32f4x.cfg

# 2. Diretorios e Flags

# Objetos (.o) ficam em DIR_OBJETOS e arquivos de dependencia (.d) em
# DPDIR, espelhando a arvore de fontes. Assim a raiz do projeto
# fica limpa e "make clean" so precisa apagar duas pastas.

OBJDIR = build
DEPDIR = deps

# Onde o compilador procura os #include 

INCDIRS := armv7m/inc stm32/inc bsp/inc hal/inc drivers/inc app/inc

# Flags de compilacao:
#   -g                 informacao de depuracao
#   -mcpu=cortex-m4    gera codigo para o nucleo do STM32F411
#   -mthumb            o Cortex-M so executa instrucoes Thumb
#   -O0                sem otimizacao: o depurador mostra o codigo como foi
#                      escrito
#   -Wall              habilita os avisos mais comuns
#   -ffreestanding     nao ha sistema operacional nem libc: o compilador nao
#                      deve supor que memcpy/memset existem
#   -I...              pastas de headers (INCDIRS)

CFLAGS = -g -mcpu=cortex-m4 -mthumb -O0 -Wall -ffreestanding \
		 $(addprefix -I, $(INCDIRS))

#Flags que pedem ao GCC para gerar, junto com o .o, um arquivo .d com a lista de headers que o .c incluiu
#   -MMD   gera o .d ignorando headers de sistema.
#   -MP    cria um alvo vazio para cada header, para que apagar ou renomear um .h nao quebre o make.
#   -MF    nome do arquivo .d; "$*" e o trecho casado pelo % da regra de padrao.

DEPFLAGS = -MMD -MP -MF $(DEPDIR)/$*.d


# Flags de ligacao:
#   -nostdlib   nao liga libc nem startup padrao.
#   -T          script que define onde cada secao vai na FLASH e na SRAM
#
# O script fica em variavel propria porque tambem entra como dependencia do
# .elf : se ele mudar, o firmware precisa ser religado.

LDSCRIPT = stm32f411-flash.ld
LFLAGS   = -nostdlib -T$(LDSCRIPT)

# 3. Fontes e objetos
#
# "=" contra ":=":
#
#   =   expansao RECURSIVA (adiada). O lado direito NAO e avaliado na
#       definicao: fica guardado como texto e e reavaliado A CADA USO.
#
#   :=  expansao SIMPLES (imediata). O lado direito e avaliado UMA vez,
#       na linha da definicao, e o resultado fica fixo.
#
# Regra pratica:
#   - valores constantes (CC, CFLAGS...): "=" serve e e o uso comum;
#   - resultado de funcao como $(wildcard) ou $(shell): use ":=". Com "="
#     o wildcard varreria o disco de novo a cada referencia a $(SRCS).

SRCDIRS := . app/src bsp/src drivers/src hal/src stm32/src armv7m/src
SRCS := $(foreach d,$(SRCDIRS),$(wildcard $(d)/*.c))

# Substituicao de padrao: troca a extensao e o prefixo de cada nome.

OBJS := $(patsubst %.c,$(OBJDIR)/%.o,$(SRCS))
DEPS := $(patsubst %.c,$(DEPDIR)/%.d,$(SRCS))

# 4. Regras
#
# Formato de uma regra:
#
#   alvo: dependencias
#   <TAB>receita

.PHONY: all clean flash test

all: $(PROGNAME).elf

# Ligacao. Variaveis automaticas usadas nas receitas:
#   $@   o alvo da regra                        (estacao.elf)
#   $<   a primeira dependencia                 (na regra de padrao: o .c)
#   $^   todas as dependencias, sem repeticao
#   $*   o trecho casado pelo % do padrao
# O .bin e gerado junto com o .elf

$(PROGNAME).elf: $(OBJS) $(LDSCRIPT)
	$(LD) $(LFLAGS) $(OBJS) -o $@
	$(CP) -O binary $@ $(PROGNAME).bin

# Gravacao: depende do .elf. "program" grava, "verify" confere o que foi gravado,
# "reset" reinicia a CPU e "exit" encerra o openocd.

flash: $(PROGNAME).elf
	$(OPENOCD) $(OCDFLAGS) -c "program $< verify reset exit"

# Regra de padrao: ensina o make a construir QUALQUER build/x/y.o a partir
# de x/y.c. O % casa com o caminho sem extensao

$(OBJDIR)/%.o: %.c
	@mkdir -p $(dir $@) $(dir $(DEPDIR)/$*.d)
	$(CC) -c $(CFLAGS) $(DEPFLAGS) $< -o $@


# 5. Dependencias automaticas.
# Carrega as dependencias geradas pelo compilador.
# Assim, quando um header mudar, o make recompila os objetos
# que utilizam esse header.

-include $(DEPS)

# 6. Limpeza

.PHONY: clean test

clean:
	$(RM) $(OBJDIR) $(DEPDIR) $(PROGNAME).elf $(PROGNAME).bin

# 7. Teste no PC.
# Parte da logica do firmware nao depende do hardware (por exemplo, as macros
# de acesso a registradores). Essa parte pode ser compilada com o gcc do PC e
# testada sem a placa: o "registrador" vira uma variavel comum.
#
# Cada teste e um programa com assert()/printf que o PC compila junto com o
# codigo testado e executa. Se algum teste falha, o make para com erro.

TESTCC = gcc
TESTFLAGS = -Wall -Wextra -g $(addprefix -I,$(INCDIRS)) -Itests
TESTDIR = $(OBJDIR)/test

test:
	@mkdir -p $(TESTDIR)
	$(TESTCC) $(TESTFLAGS) tests/test_regops.c -o $(TESTDIR)/test_regops
	$(TESTDIR)/test_regops
	$(TESTCC) $(TESTFLAGS) tests/test_delay.c hal/src/delay.c -o $(TESTDIR)/test_delay
	$(TESTDIR)/test_delay
	$(TESTCC) $(TESTFLAGS) tests/test_i2c_bus.c hal/src/i2c_bus.c -o $(TESTDIR)/test_i2c_bus
	$(TESTDIR)/test_i2c_bus
	$(TESTCC) $(TESTFLAGS) tests/test_mock_i2c_bus.c tests/mock_i2c_bus.c -o $(TESTDIR)/test_mock_i2c_bus
	$(TESTDIR)/test_mock_i2c_bus
	$(TESTCC) $(TESTFLAGS) tests/test_buttons.c drivers/src/buttons.c -o $(TESTDIR)/test_buttons
	$(TESTDIR)/test_buttons
	$(TESTCC) $(TESTFLAGS) tests/test_heat_index.c app/src/heat_index.c -o $(TESTDIR)/test_heat_index
	$(TESTDIR)/test_heat_index
	$(TESTCC) $(TESTFLAGS) tests/test_alerts.c app/src/alerts.c -o $(TESTDIR)/test_alerts
	$(TESTDIR)/test_alerts
	$(TESTCC) $(TESTFLAGS) tests/test_bme280.c drivers/src/bme280.c tests/mock_i2c_bus.c -o $(TESTDIR)/test_bme280
	$(TESTDIR)/test_bme280
	$(TESTCC) $(TESTFLAGS) tests/test_bmp280.c drivers/src/bmp280.c tests/mock_i2c_bus.c -o $(TESTDIR)/test_bmp280
	$(TESTDIR)/test_bmp280
	$(TESTCC) $(TESTFLAGS) tests/test_aht20.c drivers/src/aht20.c tests/mock_i2c_bus.c hal/src/delay.c -o $(TESTDIR)/test_aht20
	$(TESTDIR)/test_aht20
	$(TESTCC) $(TESTFLAGS) tests/test_format.c app/src/format.c -o $(TESTDIR)/test_format
	$(TESTDIR)/test_format
	$(TESTCC) $(TESTFLAGS) tests/test_ssd1306.c drivers/src/ssd1306.c drivers/src/ssd1306_font.c tests/mock_i2c_bus.c -o $(TESTDIR)/test_ssd1306
	$(TESTDIR)/test_ssd1306
	$(TESTCC) $(TESTFLAGS) tests/test_ui.c app/src/ui.c app/src/format.c drivers/src/ssd1306.c drivers/src/ssd1306_font.c tests/mock_i2c_bus.c -o $(TESTDIR)/test_ui
	$(TESTDIR)/test_ui
