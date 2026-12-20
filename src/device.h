/* The Color TV as seen from the PDP-11's bus.
 *
 * The names of registers and fields are those of the programs of the time.
 * All addresses and masks are octal.  doc/hardware.md describes the hardware
 * and tells what is known about it from what is assumed here. */

#ifndef DEVICE_H
#define DEVICE_H

#include <stdbool.h>
#include <stdint.h>

/* Picture memory */
enum {
	DEVICE_WIDTH = 576,		/* points in a line */
	DEVICE_HEIGHT = 454,		/* lines shown */
	DEVICE_LINE_WORDS = 36,		/* 16-bit words in a line */
	DEVICE_PLANES = 4,		/* bits per point */
	DEVICE_PLANE_WORDS = 16 * 1024	/* 16-bit words in a plane */
};

/* Addresses of the registers */
enum {
	LKBB = 0764100,		/* keyboards, always empty */
	COLORD = 0764102,	/* intensity for the color map */
	VIDSW = 0764104,	/* video switch */
	COLORA = 0764106,	/* address in the color map */
	TVINCR = 0764140,	/* increment and mode bits */
	TVSEL = 0764142,	/* plane or color, and write mode */
	TVRADR = 0764144,	/* byte address for TVRWIN */
	TVWC = 0764146,		/* word count of a block write */
	TVDADR = 0764150,	/* address for disk transfers */
	TVSHR = 0764152,	/* shift count, position of the window */
	TVMSK = 0764154,	/* bits that are 1 are not written */
	TVDWIN = 0764156,	/* data of disk transfers */
	TVRWIN = 0764160,	/* data at TVRADR */
	TVCNSL = 0764162	/* settings of the selected plane */
};

/* Fields of TVINCR */
enum {
	TVINC = 077,		/* increment in words */
	TVOFLO = 01000,		/* wrap around at the end of the picture */
	TVRSET = 0100000	/* reset */
};

/* Fields of TVSEL */
enum {
	TVRCNS = 077,		/* number of the plane */
	TVRWMD = 0300,		/* write mode, one of the following */
	TVNSH = 0,		/* move without shift */
	TVIOR = 0100,		/* inclusive or */
	TVXOR = 0200,		/* exclusive or */
	TVMOV = 0300		/* move */
};

/* Field of TVSHR */
enum {
	TVSHCN = 017		/* shift count */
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
	uint16_t memory[DEVICE_PLANES][DEVICE_PLANE_WORDS];
} Device;

/* Set the device to the state after power on. */
void device_init(Device *device);

/* Read or write the 16-bit word at an address of the bus.
 * The result is false if the device has no such address. */
bool device_read(Device *device, uint32_t address, uint16_t *data);
bool device_write(Device *device, uint32_t address, uint16_t data);

#endif
