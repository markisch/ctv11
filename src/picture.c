/* The picture on the Color TV, see picture.h. */

#include "picture.h"

#include <stdio.h>

/* Assumption 19: the brightness grows linearly with the intensity. */
static uint8_t
brightness(uint16_t intensity)
{
	return (uint8_t)((intensity * 255 + DEVICE_INTENSITY_MAX / 2) / DEVICE_INTENSITY_MAX);
}

void
picture_rgb(const Device *device, uint8_t rgb[PICTURE_RGB_BYTES])
{
	int x, y;

	for (y = 0; y < DEVICE_HEIGHT; y++) {
		for (x = 0; x < DEVICE_WIDTH; x++) {
			const uint16_t *color = device->colors[device_slot(device, x, y)];

			*rgb++ = brightness(color[DEVICE_RED]);
			*rgb++ = brightness(color[DEVICE_GREEN]);
			*rgb++ = brightness(color[DEVICE_BLUE]);
		}
	}
}

size_t
picture_ppm(const Device *device, uint8_t ppm[PICTURE_PPM_MAX])
{
	size_t header = (size_t)sprintf((char *)ppm, "P6\n%d %d\n255\n",
	                                DEVICE_WIDTH, DEVICE_HEIGHT);

	picture_rgb(device, ppm + header);
	return header + PICTURE_RGB_BYTES;
}
