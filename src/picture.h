/* The picture on the Color TV. */

#ifndef PICTURE_H
#define PICTURE_H

#include "device.h"

#include <stddef.h>

enum {
	PICTURE_RGB_BYTES = 3 * DEVICE_WIDTH * DEVICE_HEIGHT,
	PICTURE_PPM_MAX = PICTURE_RGB_BYTES + 32	/* with the header */
};

/* Store the red, green and blue of each point as bytes, line by line. */
void picture_rgb(const Device *device, uint8_t rgb[PICTURE_RGB_BYTES]);

/* Store the contents of a PPM file with the picture.  Scripts can read this
 * format without a library.  The result is the size of the file. */
size_t picture_ppm(const Device *device, uint8_t ppm[PICTURE_PPM_MAX]);

/* Write the picture to a PNG file.  On failure, print the reason and return
 * false. */
bool picture_save_png(const Device *device, const char *name);

#endif
