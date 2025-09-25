# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2025 Vic B <vic@4ever.vip>

NAME := athvfr

MCU := attiny85
PRG := usbasp

F_CPU := 1000000UL
FUSE_L := 0x62
FUSE_H := 0xdf
FUSE_E := 0xff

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
	avrdude -p $(MCU) -c $(PRG) -U lfuse:w:$(FUSE_L):m -U hfuse:w:$(FUSE_H):m -U efuse:w:$(FUSE_E):m

size: $(NAME).bin
	avr-size -d $<
