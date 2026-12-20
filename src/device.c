/* The Color TV as seen from the PDP-11's bus, see device.h. */

#include "device.h"

#include <string.h>

enum {
	PICTURE_BYTES = 2 * DEVICE_LINE_WORDS * DEVICE_HEIGHT	/* 77660 octal */
};

void
device_init(Device *device)
{
	memset(device, 0, sizeof *device);
}

/* A reset clears all registers and keeps the picture. */
static void
reset(Device *device)
{
	device->colord = 0;
	device->vidsw = 0;
	device->colora = 0;
	device->tvincr = 0;
	device->tvsel = 0;
	device->tvradr = 0;
	device->tvdadr = 0;
	device->tvshr = 0;
	device->tvmsk = 0;
	device->tvdwin = 0;
	device->data = 0;
	memset(device->tvcnsl, 0, sizeof device->tvcnsl);
}

/* The word of the selected plane at a byte address,
 * or NULL if there is no such plane. */
static uint16_t *
memory_word(Device *device, uint16_t address)
{
	int plane = device->tvsel & TVRCNS;

	if (plane >= DEVICE_PLANES)
		return NULL;
	return &device->memory[plane][address / 2 % DEVICE_PLANE_WORDS];
}

static uint16_t
rotate_left(uint16_t data, int count)
{
	if (count == 0)
		return data;
	return (uint16_t)(data << count | data >> (16 - count));
}

/* Combine data with the old contents of a word as TVSEL, TVSHR and TVMSK say. */
static uint16_t
combine(const Device *device, uint16_t old, uint16_t data)
{
	int mode = device->tvsel & TVRWMD;
	uint16_t mask = device->tvmsk;

	if (mode != TVNSH)
		data = rotate_left(data, device->tvshr & TVSHCN);
	if (mode == TVIOR)
		data |= old;
	else if (mode == TVXOR)
		data ^= old;
	return (uint16_t)((old & mask) | (data & ~mask));
}

/* Move TVRADR on to the next word to be written. */
static void
advance(Device *device)
{
	uint32_t address = device->tvradr + 2u * (device->tvincr & TVINC);

	if ((device->tvincr & TVOFLO) && address >= PICTURE_BYTES)
		address -= PICTURE_BYTES;
	device->tvradr = (uint16_t)address;
}

static void
write_data(Device *device, uint16_t data)
{
	uint16_t *word = memory_word(device, device->tvradr);

	if (word != NULL)
		*word = combine(device, *word, data);
	advance(device);
}

/* Write the last data again, as often as the negative count says.  The count
 * has 14 bits, and 0 stands for the whole memory.  The program on the other
 * side can't see a block in progress, because it is done at once. */
static void
write_block(Device *device, uint16_t count)
{
	int words = DEVICE_PLANE_WORDS - count % DEVICE_PLANE_WORDS;

	while (words-- > 0)
		write_data(device, device->data);
}

bool
device_read(Device *device, uint32_t address, uint16_t *data)
{
	const uint16_t *word;

	switch (address) {
	case LKBB:
		*data = 0;
		return true;
	case COLORD:
		*data = device->colord;
		return true;
	case VIDSW:
		*data = device->vidsw;
		return true;
	case COLORA:
		*data = device->colora;
		return true;
	case TVINCR:
		*data = device->tvincr;
		return true;
	case TVSEL:
		*data = device->tvsel;
		return true;
	case TVRADR:
		*data = device->tvradr;
		return true;
	case TVWC:
		*data = 0;	/* no block is in progress */
		return true;
	case TVDADR:
		*data = device->tvdadr;
		return true;
	case TVSHR:
		*data = device->tvshr;
		return true;
	case TVMSK:
		*data = device->tvmsk;
		return true;
	case TVDWIN:
		*data = device->tvdwin;
		return true;
	case TVRWIN:
		word = memory_word(device, device->tvradr);
		*data = word != NULL ? *word : 0;
		return true;
	case TVCNSL:
		*data = device->tvcnsl[device->tvsel & TVRCNS];
		return true;
	default:
		return false;
	}
}

bool
device_write(Device *device, uint32_t address, uint16_t data)
{
	switch (address) {
	case LKBB:
		return true;
	case COLORD:
		device->colord = data;
		return true;
	case VIDSW:
		device->vidsw = data;
		return true;
	case COLORA:
		device->colora = data;
		return true;
	case TVINCR:
		if (data & TVRSET)
			reset(device);
		else
			device->tvincr = data;
		return true;
	case TVSEL:
		device->tvsel = data;
		return true;
	case TVRADR:
		device->tvradr = data;
		return true;
	case TVWC:
		write_block(device, data);
		return true;
	case TVDADR:
		device->tvdadr = data;
		return true;
	case TVSHR:
		device->tvshr = data;
		return true;
	case TVMSK:
		device->tvmsk = data;
		return true;
	case TVDWIN:
		device->tvdwin = data;
		return true;
	case TVRWIN:
		device->data = data;
		write_data(device, data);
		return true;
	case TVCNSL:
		device->tvcnsl[device->tvsel & TVRCNS] = data;
		return true;
	default:
		return false;
	}
}
