/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (c) 2025 Vic B <vic@4ever.vip> */

/* Based on GPL 3+ Arduino code from
 *   https://www.hackster.io/sbinder/attiny85-powered-high-voltage-avr-programmer-3324e1
 * which is adapted from code and design by Paul Willoughby
 *   http://www.rickety.us/2010/03/arduino-avr-high-voltage-serial-programmer/
 * and Wayne Holder
 *   https://sites.google.com/site/wayneholder/attiny-fuse-reset
 *
 * Chip Erase function adapted from Uri Shaked's version at
 *   https://blog.wokwi.com/removing-a-curse-from-attiny85-fuses/
 *   https://github.com/wokwi/attiny-hvsp-programmer/
 */

#include <avr/io.h>
#include <util/delay.h>

/* pins */
#define RST	4
#define SCI	3
#define SDO	2
#define SII	1
#define SDI	0

/* fuse programming instructions */
#define FUSEH	0x747C
#define FUSEL	0x646C
#define FUSEE	0x666E

/* device signatures */
#define TINY13	0x9007
#define TINY24	0x910B
#define TINY25	0x9108
#define TINY44	0x9207
#define TINY45	0x9206
#define TINY84	0x930C
#define TINY85	0x930B

typedef unsigned char uchar;
typedef unsigned int uint;

/* fuse values for verification */
register uchar fusel asm("r13");
register uchar fuseh asm("r14");
register uchar fusee asm("r15");

uchar prg(uchar d, uchar i)
{
	uint od = (uint) d << 2;
	uint oi = (uint) i << 2;
	char b;
	uint r = 0;

	while (!(PINB & (1 << SDO)));

	for (b = 10; b >= 0; b--) {
		if (od & (1 << b))
			PORTB |= (1 << SDI);
		else
			PORTB &= ~(1 << SDI);
		if (oi & (1 << b))
			PORTB |= (1 << SII);
		else
			PORTB &= ~(1 << SII);

		r <<= 1;
		r |= !!(PINB & (1 << SDO));

		PORTB |= (1 << SCI);
		PORTB &= ~(1 << SCI);
	}
	return r >> 2;
}

void chip_ers()
{
	prg(0x80, 0x4C);
	prg(0x00, 0x64);
	prg(0x00, 0x6C);
}

void fuse_set(uint fuse, uchar val)
{
	prg(0x40, 0x4C);
	prg(val, 0x2C);
	prg(0x00, (uchar) (fuse >> 8));
	prg(0x00, (uchar) fuse);
}

void fuse_get()
{
	prg(0x04, 0x4C);
	prg(0x00, 0x68);
	fusel = prg(0x00, 0x6C);

	prg(0x04, 0x4C);
	prg(0x00, 0x7A);
	fuseh = prg(0x00, 0x7E);

	prg(0x04, 0x4C);
	prg(0x00, 0x6A);
	fusee = prg(0x00, 0x6E);
}

inline uint sig_get()
{
	uchar i;
	uint r = 0;

	for (i = 1; i < 3; i++) {
		prg(0x08, 0x4C);
		prg(i, 0x0C);
		prg(0x00, 0x68);
		r = (r << 8) + prg(0x00, 0x6C);
	}
	return r;
}

__attribute__((naked))
__attribute__((section(".ctors")))
void main()
{
	uint sig;
	uchar err = 0;

	/* initialize r1 and stack */
	asm volatile("eor r1, r1");
	SREG = 0;
#ifdef SPH
	SPH = RAMEND >> 8;
#endif
	SPL = RAMEND & 0xFF;

	/* initialize IO */
	DDRB = (1 << RST) | (1 << SDI) | (1 << SII) | (1 << SCI) | (1 << SDO);

	/* enter HVSP mode */
	PORTB = (1 << RST);
	_delay_us(30);
	PORTB &= ~(1 << RST);
	_delay_us(10);
	DDRB &= ~(1 << SDO);
	_delay_us(300);

	/* get signature and set & verify fuses */
	sig = sig_get();
	if (sig == TINY13) {
		chip_ers();
		fuse_set(FUSEL, 0x6A);
		fuse_set(FUSEH, 0xFF);
		fuse_get();
		if (fusel != 0x6A || fuseh != 0xFF)
			err = 0x3F;
	} else if (sig == TINY24 || sig == TINY44 || sig == TINY84 ||
		sig == TINY25 || sig == TINY45 || sig == TINY85) {
		chip_ers();
		fuse_set(FUSEL, 0x62);
		fuse_set(FUSEH, 0xDF);
		fuse_set(FUSEE, 0xFF);
		fuse_get();
		if (fusel != 0x62 || fuseh != 0xDF || fusee != 0xFF)
			err = 0x3F;
	} else
		err = 0xFF;

	/* exit HVSP mode */
	PORTB |= (1 << RST);
	PORTB &= ~((1 << SCI));

	if (!err)
		goto end;

blink:	/* blink LED on SCI to indicate error */
	PORTB ^= (1 << SCI);
	/* delay for cca. err*256*4 clocks */
	register uchar cnt0 = err, cnt1;
	asm volatile(
		"loop0: ldi %1, 0xFF\n\t"
		"loop1: nop\n\t"
		"dec %1\n\t"
		"brne loop1\n\t"
		"dec %0\n\t"
		"brne loop0"
		: "=r"(cnt0), "=r"(cnt1) : "0"(cnt0)
	);
	goto blink;

end:	/* stop program */
	goto end;
}
