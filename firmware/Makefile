CROSS_COMPILE = arm-none-eabi-

CC = $(CROSS_COMPILE)gcc
OBJCOPY = $(CROSS_COMPILE)objcopy
SIZE = $(CROSS_COMPILE)size

TARGET = estacao_monitoramento

CPU = -mcpu=cortex-m4 -mthumb

CFLAGS = $(CPU) -std=c11 -Wall -Wextra -O0 -g3
CFLAGS += -ffunction-sections -fdata-sections

INCLUDES = -Iarmv7m/inc
INCLUDES += -Istm32/inc
INCLUDES += -Ibsp/inc
INCLUDES += -Ihal/inc
INCLUDES += -Idrivers/inc
INCLUDES += -Iapp/inc

LDFLAGS = $(CPU) -nostdlib
LDFLAGS += -Tstm32f411-flash.ld
LDFLAGS += -Wl,--gc-sections
LDFLAGS += -Wl,-Map=$(TARGET).map

SOURCES = startup.c

SOURCES += $(wildcard armv7m/src/*.c)
SOURCES += $(wildcard stm32/src/*.c)
SOURCES += $(wildcard bsp/src/*.c)
SOURCES += $(wildcard hal/src/*.c)
SOURCES += $(wildcard drivers/src/*.c)
SOURCES += $(wildcard app/src/*.c)

OBJECTS = $(SOURCES:.c=.o)

all: $(TARGET).elf $(TARGET).bin

$(TARGET).elf: $(OBJECTS)
	$(CC) $(LDFLAGS) $(OBJECTS) -lgcc -o $@
	$(SIZE) $@

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET).elf $(TARGET).bin $(TARGET).map

.PHONY: all clean test

TEST_CC = gcc

test: tests/test_regops.c
	$(TEST_CC) -std=c11 -Wall -Wextra -Iarmv7m/inc $< -o /tmp/test_regops
	/tmp/test_regops
