/* The Color TV as seen from the PDP-11's bus, see device.h. */

#include "device.h"

#include <string.h>

enum {
	PICTURE_WORDS = DEVICE_LINE_WORDS * DEVICE_HEIGHT,
	PICTURE_BYTES = 2 * PICTURE_WORDS	/* 77660 octal */
};

void
device_init(Device *device)
{
	memset(device, 0, sizeof *device);
	memset(device->map_source, VIDSW_BLANK, sizeof device->map_source);
}

/* Note that a program depends on an assumption. */
static void
note_assumption(Device *device, int number)
{
	uint32_t bit = (uint32_t)1 << number;

	if (!(device->assumptions & bit)) {
		device->assumptions |= bit;
		device->new_assumptions |= bit;
	}
}

/* Assumption 3: a reset clears all registers, also the bits written to TVINCR
 * together with the reset bit, and keeps the picture, the color map and the
 * connections of the video switch. */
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

/* The word of the selected plane at a byte address, or NULL if there is no
 * such plane.
 * Assumption 4: the highest bit of the address has no effect. */
static uint16_t *
memory_word(Device *device, uint16_t address)
{
	int plane = device->tvsel & TVRCNS;

	if (plane >= DEVICE_PLANES || address >= 2 * DEVICE_PLANE_WORDS)
		note_assumption(device, 4);
	if (plane >= DEVICE_PLANES)
		return NULL;
	return &device->memory[plane][address / 2 % DEVICE_PLANE_WORDS];
}

/* Assumption 5: the shift is a rotation to the left. */
static uint16_t
rotate_left(uint16_t data, int count)
{
	if (count == 0)
		return data;
	return (uint16_t)(data << count | data >> (16 - count));
}

/* Change the bits of a word that are 1 in select, in the write mode of TVSEL. */
static void
change_word(const Device *device, uint16_t *word, uint16_t data, uint16_t select)
{
	data &= select;
	switch (device->tvsel & TVRWMD) {
	case TVIOR:
		*word |= data;
		break;
	case TVXOR:
		*word ^= data;
		break;
	default:
		*word = (uint16_t)((*word & ~select) | data);
		break;
	}
}

/* Give the points that are 1 in select the color in TVSEL.  The color number
 * in TVCNSL tells a plane which bit of the color it holds, counted from 1.
 * The memory holds the bits inverted.
 * Assumption 6: points that are 0 in the data keep their color.
 * Assumption 7: a plane with the number 0 doesn't take part.
 * Assumption 8: the write modes apply to each plane.
 * Assumption 14: the number n stands for bit n - 1. */
static void
write_color(Device *device, int address, uint16_t select)
{
	int color = device->tvsel & TVRCNS;
	int plane;

	if (device->tvsel & TVRWMD && (device->tvsel & TVRWMD) != TVMOV)
		note_assumption(device, 8);
	for (plane = 0; plane < DEVICE_PLANES; plane++) {
		int number = (device->tvcnsl[plane] & TVCLR) >> 13;
		uint16_t data;

		if (number == 0) {
			note_assumption(device, 7);
			continue;
		}
		data = color >> (number - 1) & 1 ? 0 : 0177777;
		change_word(device, &device->memory[plane][address], data, select);
	}
}

/* Move TVRADR on to the next word to be written.
 * Assumption 9: with TVOFLO, the address wraps after the last line shown. */
static void
advance(Device *device)
{
	uint32_t address = device->tvradr + 2u * (device->tvincr & TVINC);

	if ((device->tvincr & TVOFLO) && address >= PICTURE_BYTES) {
		note_assumption(device, 9);
		address -= PICTURE_BYTES;
	}
	device->tvradr = (uint16_t)address;
}

/* Write data at a byte address of the picture memory.
 * Assumption 5: the mask applies to the data after the shift. */
static void
write_memory(Device *device, uint16_t address, uint16_t data)
{
	uint16_t select = (uint16_t)~device->tvmsk;
	uint16_t *word;

	if (address >= 2 * DEVICE_PLANE_WORDS)
		note_assumption(device, 4);
	if ((device->tvsel & TVRWMD) != TVNSH && (device->tvshr & TVSHCN) != 0) {
		note_assumption(device, 5);
		data = rotate_left(data, device->tvshr & TVSHCN);
	}
	if (device->tvincr & TVCLRW) {
		if ((data & select) != select)
			note_assumption(device, 6);
		write_color(device, address / 2 % DEVICE_PLANE_WORDS, data & select);
	} else {
		word = memory_word(device, address);
		if (word != NULL)
			change_word(device, word, data, select);
	}
}

/* Write data at TVRADR and move on. */
static void
write_data(Device *device, uint16_t data)
{
	write_memory(device, device->tvradr, data);
	advance(device);
}

/* Write the last data again, as often as the negative count says.  0 stands
 * for the whole memory.  Unlike the hardware, this does the block at once.
 * Assumption 10: the count has 14 bits. */
static void
write_block(Device *device, uint16_t count)
{
	int words = DEVICE_PLANE_WORDS - count % DEVICE_PLANE_WORDS;

	if (count != 0 && count < 0140000)
		note_assumption(device, 10);
	while (words-- > 0)
		write_data(device, device->data);
}

/* Connect a source to an output.  Only the outputs to the color map matter,
 * because the other ones led to the black and white TVs. */
static void
switch_video(Device *device)
{
	int input = ((device->vidsw & VIDSW_OUTPUT) >> 8) - VIDSW_MAP;

	if (input >= 0 && input < DEVICE_MAP_INPUTS)
		device->map_source[input] = device->vidsw & VIDSW_SOURCE;
}

/* Store the intensity in COLORD for the colors that are 0 in COLORA. */
static void
write_color_map(Device *device)
{
	uint16_t *color = device->colors[device->colora & COLORA_SLOT];
	uint16_t intensity = device->colord & DEVICE_INTENSITY_MAX;

	if (!(device->colora & COLORA_RED))
		color[DEVICE_RED] = intensity;
	if (!(device->colora & COLORA_GREEN))
		color[DEVICE_GREEN] = intensity;
	if (!(device->colora & COLORA_BLUE))
		color[DEVICE_BLUE] = intensity;
}

/* Find the address in the picture memory for an address of the bus.  The
 * result is false if it is not in the memory window.
 * Assumption 16: the window has no addresses while it is not active. */
static bool
window_address(const Device *device, uint32_t address, uint16_t *result)
{
	uint32_t start = (uint32_t)((device->tvshr & TVMAP) >> 8) * 2 * 4096;

	if (!(device->tvshr & TVAMAP) || address % 2 != 0)
		return false;
	if (address < start || address >= start + 2 * DEVICE_PLANE_WORDS)
		return false;
	*result = (uint16_t)(address - start);
	return true;
}

bool
device_read(Device *device, uint32_t address, uint16_t *data)
{
	const uint16_t *word;
	uint16_t memory_address;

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
		/* Assumption 13: reading leaves TVRADR alone. */
		/* Assumption 4: a plane that doesn't exist reads as 0. */
		word = memory_word(device, device->tvradr);
		*data = word != NULL ? *word : 0;
		return true;
	case TVCNSL:
		*data = device->tvcnsl[device->tvsel & TVRCNS];
		return true;
	default:
		/* Assumption 18: color write mode makes no difference. */
		if (!window_address(device, address, &memory_address))
			return false;
		if (device->tvincr & TVCLRW)
			note_assumption(device, 18);
		word = memory_word(device, memory_address);
		*data = word != NULL ? *word : 0;
		return true;
	}
}

bool
device_write(Device *device, uint32_t address, uint16_t data)
{
	uint16_t memory_address;

	switch (address) {
	case LKBB:
		return true;
	case COLORD:
		device->colord = data;
		return true;
	case VIDSW:
		device->vidsw = data;
		switch_video(device);
		return true;
	case COLORA:
		device->colora = data;
		write_color_map(device);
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
		if (data & TVSCRL)
			note_assumption(device, 12);
		return true;
	default:
		/* Assumption 17: mode, shift and mask apply as for TVRWIN,
		 * and TVRADR keeps its value. */
		if (!window_address(device, address, &memory_address))
			return false;
		write_memory(device, memory_address, data);
		return true;
	}
}

/* Assumption 11: a plane is shown inverted, unless TVREV is set.
 * Assumption 12: scrolled pictures go on with the first line of the memory
 * after the last one.
 * Assumption 15: a blank input of the color map counts as 0. */
int
device_slot(const Device *device, int x, int y)
{
	int slot = 0;
	int input;

	for (input = 0; input < DEVICE_MAP_INPUTS; input++) {
		int plane = device->map_source[input];
		uint16_t console, word;
		int address, bit;

		if (plane >= DEVICE_PLANES)
			continue;
		console = device->tvcnsl[plane];
		address = y * DEVICE_LINE_WORDS + x / 16 + 4 * (console & TVSCRL);
		word = device->memory[plane][address % PICTURE_WORDS];
		bit = word >> (15 - x % 16) & 1;
		if (!(console & TVREV))
			bit = !bit;
		slot |= bit << input;
	}
	return slot;
}
