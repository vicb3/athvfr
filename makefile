# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2025 Vic B <vic@4ever.vip>

NAME := athvfr

# target MCU and programmer
MCU := attiny85
PRG := usbasp

ifeq ($(subst 13a,13,$(MCU)), attiny13)
# ATtiny13 / ATtiny13A
F_CPU := 1200000UL
FUSEL := 0x6A
FUSEH := 0xFF
else
# ATtiny25 / ATtiny45 / ATtiny85
F_CPU := 1000000UL
FUSEL := 0x62
FUSEH := 0xDF
FUSEE := 0xFF
endif

FUSES := -U lfuse:w:$(FUSEL):m -U hfuse:w:$(FUSEH):m
ifdef FUSEE
FUSES += -U efuse:w:$(FUSEE):m
endif

CC := avr-gcc
CFLAGS := -Os -DF_CPU=$(F_CPU) -mmcu=$(MCU) -nostartfiles

%.bin: %.o
	$(CC) $(CFLAGS) -o $@ $<

%.hex: %.bin
	avr-objcopy -j .text -j .data -O ihex $< $@

$(NAME).hex: $(NAME).bin
$(NAME).bin: $(NAME).o
$(NAME).o: $(NAME).c makefile

.PHONY: clean disasm flash fuse size

clean:
	rm -f $(NAME).o $(NAME).bin $(NAME).hex

disasm: $(NAME).bin
	avr-objdump -d $<

flash: $(NAME).hex
	avrdude -p $(MCU) -c $(PRG) -U flash:w:$(NAME).hex

fuse:
	avrdude -p $(MCU) -c $(PRG) $(FUSES)

size: $(NAME).bin
	avr-size -d $<
