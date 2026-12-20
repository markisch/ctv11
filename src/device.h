/* The Color TV as seen from the PDP-11's bus.
 *
 * The names of registers and fields are those of the programs of the time.
 * All addresses and masks are octal.
 *
 * No manual of the hardware is known.  Where the behavior is not proven by
 * the programs of the time, a comment says "Assumption" with the number
 * under which doc/hardware.md gives the reasons.  Behavior without such a
 * comment has evidence, also given there. */

#ifndef DEVICE_H
#define DEVICE_H

#include <stdbool.h>
#include <stdint.h>

/* Picture memory */
enum {
	DEVICE_WIDTH = 576,		/* points in a line */
	DEVICE_HEIGHT = 454,		/* lines shown, Assumption 1 */
	DEVICE_LINE_WORDS = 36,		/* 16-bit words in a line */
	DEVICE_PLANES = 4,		/* bits per point */
	DEVICE_PLANE_WORDS = 16 * 1024	/* 16-bit words in a plane */
};

/* Color map */
enum {
	DEVICE_SLOTS = 64,		/* colors in the map */
	DEVICE_MAP_INPUTS = 6,		/* video inputs, one for each bit of a slot */
	DEVICE_INTENSITY_MAX = 0777	/* brightest value */
};

enum { DEVICE_RED, DEVICE_GREEN, DEVICE_BLUE };

/* Addresses of the registers */
enum {
	LKBB = 0764100,		/* keyboards, not emulated, always empty */
	COLORD = 0764102,	/* intensity for the color map */
	VIDSW = 0764104,	/* video switch */
	COLORA = 0764106,	/* address in the color map */
	TVINCR = 0764140,	/* increment and mode bits */
	TVSEL = 0764142,	/* plane or color, and write mode */
	TVRADR = 0764144,	/* byte address for TVRWIN */
	TVWC = 0764146,		/* word count of a block write */
	TVDADR = 0764150,	/* address for disk transfers, not emulated */
	TVSHR = 0764152,	/* shift count, position of the window */
	TVMSK = 0764154,	/* bits that are 1 are not written */
	TVDWIN = 0764156,	/* data of disk transfers, not emulated */
	TVRWIN = 0764160,	/* data at TVRADR */
	TVCNSL = 0764162	/* settings of the selected plane */
};

/* Fields of VIDSW */
enum {
	VIDSW_SOURCE = 0377,	/* number of a plane, others are blank */
	VIDSW_OUTPUT = 0177400,
	VIDSW_MAP = 030,	/* output to the lowest input of the color map */
	VIDSW_BLANK = 017	/* source without a picture */
};

/* Fields of COLORA */
enum {
	COLORA_SLOT = 077,	/* number of the color */
	COLORA_BLUE = 0100,	/* a bit that is 0 selects this part */
	COLORA_GREEN = 0200,
	COLORA_RED = 0400
};

/* Fields of TVINCR */
enum {
	TVINC = 077,		/* increment in words */
	TVCLRW = 0400,		/* color write mode */
	TVOFLO = 01000,		/* wrap around at the end of the picture */
	TVRSET = 0100000	/* reset */
};

/* Fields of TVSEL */
enum {
	TVRCNS = 077,		/* number of the plane or color */
	TVRWMD = 0300,		/* write mode, one of the following */
	TVNSH = 0,		/* move without shift */
	TVIOR = 0100,		/* inclusive or */
	TVXOR = 0200,		/* exclusive or */
	TVMOV = 0300		/* move */
};

/* Fields of TVSHR */
enum {
	TVSHCN = 017,		/* shift count */
	TVMAP = 017400,		/* start of the memory window in 4K words */
	TVAMAP = 020000		/* activate the memory window */
};

/* Fields of TVCNSL */
enum {
	TVSCRL = 07777,		/* scroll position in 64-bit words */
	TVREV = 010000,		/* show the plane inverted */
	TVCLR = 0160000		/* color number */
};

typedef struct Device {
	uint16_t colord;
	uint16_t vidsw;
	uint16_t colora;
	uint16_t tvincr;
	uint16_t tvsel;
	uint16_t tvradr;
	uint16_t tvdadr;
	uint16_t tvshr;
	uint16_t tvmsk;
	uint16_t tvdwin;
	uint16_t data;		/* last data written to TVRWIN */
	uint16_t tvcnsl[TVRCNS + 1];
	uint8_t map_source[DEVICE_MAP_INPUTS];	/* set with VIDSW */
	uint16_t colors[DEVICE_SLOTS][3];
	uint16_t memory[DEVICE_PLANES][DEVICE_PLANE_WORDS];

	/* Bit n stands for Assumption n.  The doubtful ones are noted here when
	 * a program depends on them for the first time. */
	uint32_t assumptions;
	uint32_t new_assumptions;	/* not yet reported */
} Device;

/* Set the device to the state after power on, with all memory 0 and the color
 * map connected to nothing.
 * Assumption 2: the real device surely held random contents then. */
void device_init(Device *device);

/* Read or write the 16-bit word at an address of the bus.  This is a register
 * or, if TVSHR activates the memory window, a word of the selected plane.
 * The result is false if the device has no such address. */
bool device_read(Device *device, uint32_t address, uint16_t *data);
bool device_write(Device *device, uint32_t address, uint16_t data);

/* Return the slot of the color map that a point of the picture shows.
 * x counts from the left and y from the top. */
int device_slot(const Device *device, int x, int y);

#endif
