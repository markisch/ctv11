/* Test of the picture. */

#include "check.h"
#include "picture.h"

#include <png.h>
#include <string.h>

static Device device;
static uint8_t ppm[PICTURE_PPM_MAX];

static void
set_color(int slot, uint16_t red, uint16_t green, uint16_t blue)
{
	device.colors[slot][DEVICE_RED] = red;
	device.colors[slot][DEVICE_GREEN] = green;
	device.colors[slot][DEVICE_BLUE] = blue;
}

static void
check_point(const uint8_t *rgb, int x, int y, int red, int green, int blue)
{
	const uint8_t *point = rgb + 3 * (y * DEVICE_WIDTH + x);

	CHECK_EQUAL(point[0], (unsigned)red);
	CHECK_EQUAL(point[1], (unsigned)green);
	CHECK_EQUAL(point[2], (unsigned)blue);
}

/* Save the picture and read it back. */
static void
test_png(const uint8_t *expected)
{
	static const char name[] = "test_picture.png";
	static uint8_t rgb[PICTURE_RGB_BYTES];
	png_image image;

	CHECK_EQUAL(picture_save_png(&device, name), true);
	memset(&image, 0, sizeof image);
	image.version = PNG_IMAGE_VERSION;
	CHECK_EQUAL(png_image_begin_read_from_file(&image, name) != 0, true);
	CHECK_EQUAL(image.width, DEVICE_WIDTH);
	CHECK_EQUAL(image.height, DEVICE_HEIGHT);
	image.format = PNG_FORMAT_RGB;
	if (PNG_IMAGE_SIZE(image) == sizeof rgb)
		png_image_finish_read(&image, NULL, rgb, 0, NULL);
	CHECK_EQUAL(memcmp(rgb, expected, sizeof rgb), 0);
	remove(name);

	CHECK_EQUAL(picture_save_png(&device, "no-such-directory/picture.png"), false);
}

int
main(void)
{
	static const char header[] = "P6\n576 454\n255\n";
	const size_t header_size = sizeof header - 1;
	const uint8_t *rgb = ppm + header_size;

	/* Plane 0 drives the lowest input of the color map, the others are
	 * blank.  So the points show slot 1, or slot 0 where the memory has a 1. */
	device_init(&device);
	device.map_source[0] = 0;
	device.memory[0][0] = 0100000;
	device.memory[0][DEVICE_HEIGHT * DEVICE_LINE_WORDS - 1] = 0000001;
	set_color(0, DEVICE_INTENSITY_MAX, 0, 0);
	set_color(1, 0, 0400, DEVICE_INTENSITY_MAX);

	CHECK_EQUAL(picture_ppm(&device, ppm), header_size + 3 * 576 * 454);
	CHECK_EQUAL(memcmp(ppm, header, header_size), 0);
	check_point(rgb, 0, 0, 255, 0, 0);
	check_point(rgb, 1, 0, 0, 128, 255);
	check_point(rgb, 0, 1, 0, 128, 255);
	check_point(rgb, DEVICE_WIDTH - 1, DEVICE_HEIGHT - 1, 255, 0, 0);
	test_png(rgb);
	return check_result();
}
