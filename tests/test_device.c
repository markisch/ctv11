/* Tests of the registers and of writing to the picture memory.
 *
 * "Assumption" marks rules that the sources don't prove, with their number in
 * doc/hardware.md. */

#include "check.h"
#include "device.h"

static Device device;

static uint16_t
read_word(uint32_t address)
{
	uint16_t data = 0;

	CHECK_EQUAL(device_read(&device, address, &data), true);
	return data;
}

static void
write_word(uint32_t address, uint16_t data)
{
	CHECK_EQUAL(device_write(&device, address, data), true);
}

/* Write data over a word that holds old, and return what is there then. */
static uint16_t
write_over(uint16_t old, uint16_t data)
{
	device.memory[0][0] = old;
	write_word(TVRADR, 0);
	write_word(TVRWIN, data);
	return device.memory[0][0];
}

/* Connect an input of the color map. */
static void
connect(int input, int source)
{
	write_word(VIDSW, (VIDSW_MAP + input) << 8 | source);
}

/* Connect plane 0 to the lowest input of the color map, and so on. */
static void
connect_planes(void)
{
	int plane;

	for (plane = 0; plane < DEVICE_PLANES; plane++)
		connect(plane, plane);
}

static void
test_registers(void)
{
	static const uint32_t registers[] = {
		COLORD, VIDSW, COLORA, TVSEL, TVRADR, TVDADR, TVSHR, TVMSK, TVDWIN, TVCNSL
	};
	size_t i;

	device_init(&device);
	for (i = 0; i < sizeof registers / sizeof registers[0]; i++) {
		write_word(registers[i], 012345);
		CHECK_EQUAL(read_word(registers[i]), 012345);
	}
	write_word(TVINCR, 01044);
	CHECK_EQUAL(read_word(TVINCR), 01044);
	CHECK_EQUAL(read_word(LKBB), 0);
}

static void
test_other_addresses(void)
{
	uint16_t data;

	device_init(&device);
	CHECK_EQUAL(device_read(&device, 0764110, &data), false);
	CHECK_EQUAL(device_write(&device, 0764110, 0), false);
	CHECK_EQUAL(device_read(&device, 0764164, &data), false);
	CHECK_EQUAL(device_read(&device, TVSEL + 1, &data), false);
}

/* Each plane has a TVCNSL of its own. */
static void
test_console_register(void)
{
	device_init(&device);
	write_word(TVSEL, 1);
	write_word(TVCNSL, 0040000);
	write_word(TVSEL, 2);
	write_word(TVCNSL, 0060000);
	write_word(TVSEL, 1);
	CHECK_EQUAL(read_word(TVCNSL), 0040000);
}

/* Assumption 3.  A reset clears the registers, with all of TVINCR, and keeps the
 * picture, the color map and the video switch. */
static void
test_reset(void)
{
	device_init(&device);
	write_word(TVRWIN, 0123456);
	write_word(COLORD, 0765);
	write_word(COLORA, 3);
	connect(2, 1);
	write_word(TVMSK, 0177777);
	write_word(TVSHR, 035400);
	write_word(TVINCR, 0177774);
	CHECK_EQUAL(read_word(TVINCR), 0);
	CHECK_EQUAL(read_word(TVMSK), 0);
	CHECK_EQUAL(read_word(TVSHR), 0);
	CHECK_EQUAL(device.colors[3][DEVICE_RED], 0765);
	CHECK_EQUAL(device.map_source[2], 1);
	CHECK_EQUAL(read_word(TVRWIN), 0123456);
}

static void
test_planes(void)
{
	device_init(&device);
	write_word(TVRADR, 0110);
	write_word(TVSEL, 2);
	write_word(TVRWIN, 0123456);
	CHECK_EQUAL(read_word(TVRWIN), 0123456);
	CHECK_EQUAL(device.memory[2][DEVICE_LINE_WORDS], 0123456);
	write_word(TVSEL, 1);
	CHECK_EQUAL(read_word(TVRWIN), 0);

	/* Assumption 4.  Other planes don't exist. */
	write_word(TVSEL, DEVICE_PLANES);
	write_word(TVRWIN, 0123456);
	CHECK_EQUAL(read_word(TVRWIN), 0);
}

static void
test_write_modes(void)
{
	device_init(&device);
	write_word(TVSEL, TVNSH);
	CHECK_EQUAL(write_over(0000777, 0070707), 0070707);
	write_word(TVSEL, TVMOV);
	CHECK_EQUAL(write_over(0000777, 0070707), 0070707);
	write_word(TVSEL, TVIOR);
	CHECK_EQUAL(write_over(0000777, 0070707), 0070777);
	write_word(TVSEL, TVXOR);
	CHECK_EQUAL(write_over(0000777, 0070707), 0070070);
}

/* Bits that are 1 in the mask keep their value in every mode. */
static void
test_mask(void)
{
	static const uint16_t modes[] = { TVNSH, TVIOR, TVXOR, TVMOV };
	size_t i;

	device_init(&device);
	write_word(TVMSK, 0177400);
	for (i = 0; i < sizeof modes / sizeof modes[0]; i++) {
		write_word(TVSEL, modes[i]);
		CHECK_EQUAL(write_over(0052400, 0125377), 0052777);
	}
}

/* Assumption 5.  The shift is a rotation to the left, and the mask applies to the
 * shifted data. */
static void
test_shift(void)
{
	device_init(&device);
	write_word(TVSHR, 4);
	write_word(TVSEL, TVMOV);
	CHECK_EQUAL(write_over(0, 0100001), 0000030);
	write_word(TVMSK, 0177760);
	CHECK_EQUAL(write_over(0, 0100001), 0000010);
	write_word(TVMSK, 0);
	write_word(TVSEL, TVNSH);
	CHECK_EQUAL(write_over(0, 0100001), 0100001);
}

static void
test_increment(void)
{
	device_init(&device);
	write_word(TVINCR, DEVICE_LINE_WORDS);
	write_word(TVRADR, 2);
	write_word(TVRWIN, 1);
	CHECK_EQUAL(read_word(TVRADR), 0112);
	write_word(TVRWIN, 2);
	CHECK_EQUAL(device.memory[0][1], 1);
	CHECK_EQUAL(device.memory[0][1 + DEVICE_LINE_WORDS], 2);

	/* Assumption 13.  Reading leaves the address alone. */
	write_word(TVRADR, 2);
	read_word(TVRWIN);
	CHECK_EQUAL(read_word(TVRADR), 2);
}

/* Assumption 9.  The picture ends after 454 lines, and only TVOFLO makes the
 * address wrap there. */
static void
test_wraparound(void)
{
	device_init(&device);
	write_word(TVINCR, 1);
	write_word(TVRADR, 077656);
	write_word(TVRWIN, 0);
	CHECK_EQUAL(read_word(TVRADR), 077660);

	write_word(TVINCR, TVOFLO | 1);
	write_word(TVRADR, 077656);
	write_word(TVRWIN, 0);
	CHECK_EQUAL(read_word(TVRADR), 0);

	write_word(TVINCR, TVOFLO | DEVICE_LINE_WORDS);
	write_word(TVRADR, 077656);
	write_word(TVRWIN, 0);
	CHECK_EQUAL(read_word(TVRADR), 0106);
}

/* Return how many words of plane 0 have the given value. */
static int
count_words(uint16_t value)
{
	int i, count = 0;

	for (i = 0; i < DEVICE_PLANE_WORDS; i++)
		if (device.memory[0][i] == value)
			count++;
	return count;
}

/* The write to TVRWIN is the first word of a block, TVWC adds the others. */
static void
test_block(void)
{
	device_init(&device);
	write_word(TVINCR, DEVICE_LINE_WORDS);
	write_word(TVRWIN, 0123456);
	write_word(TVWC, (uint16_t)-3);
	CHECK_EQUAL(count_words(0123456), 4);
	CHECK_EQUAL(device.memory[0][3 * DEVICE_LINE_WORDS], 0123456);
	CHECK_EQUAL(read_word(TVRADR), 4 * 2 * DEVICE_LINE_WORDS);
	CHECK_EQUAL(read_word(TVWC), 0);
}

/* Mode, mask and shift apply to each word of a block. */
static void
test_block_combines(void)
{
	device_init(&device);
	device.memory[0][0] = 0000001;
	device.memory[0][1] = 0000020;
	write_word(TVINCR, 1);
	write_word(TVSEL, TVXOR);
	write_word(TVSHR, 4);
	write_word(TVMSK, 0177400);
	write_word(TVRWIN, 0000021);
	write_word(TVWC, (uint16_t)-1);
	CHECK_EQUAL(device.memory[0][0], 0000021);
	CHECK_EQUAL(device.memory[0][1], 0000000);
}

/* A count of 0 fills all 16K words. */
static void
test_block_fills_memory(void)
{
	device_init(&device);
	write_word(TVINCR, 1);
	write_word(TVRWIN, 0177777);
	write_word(TVWC, 0);
	CHECK_EQUAL(count_words(0177777), DEVICE_PLANE_WORDS);
	CHECK_EQUAL(read_word(TVWC), 0);
}

/* Assumption 9.  A block with TVOFLO goes on at the top of the picture. */
static void
test_block_wraps(void)
{
	device_init(&device);
	write_word(TVINCR, TVOFLO | 1);
	write_word(TVRADR, 077656);
	write_word(TVRWIN, 0123456);
	write_word(TVWC, (uint16_t)-2);
	CHECK_EQUAL(device.memory[0][DEVICE_LINE_WORDS * DEVICE_HEIGHT - 1], 0123456);
	CHECK_EQUAL(device.memory[0][0], 0123456);
	CHECK_EQUAL(device.memory[0][1], 0123456);
	CHECK_EQUAL(count_words(0123456), 3);
}

/* TVRTLE adds 300 to the slot for red, 500 for green and 600 for blue. */
static void
test_color_map(void)
{
	device_init(&device);
	write_word(COLORD, 0111);
	write_word(COLORA, 0303);
	write_word(COLORD, 0222);
	write_word(COLORA, 0503);
	write_word(COLORD, 0333);
	write_word(COLORA, 0603);
	CHECK_EQUAL(device.colors[3][DEVICE_RED], 0111);
	CHECK_EQUAL(device.colors[3][DEVICE_GREEN], 0222);
	CHECK_EQUAL(device.colors[3][DEVICE_BLUE], 0333);

	/* All three parts at once, with 9 bits each */
	write_word(COLORD, 0177765);
	write_word(COLORA, 077);
	CHECK_EQUAL(device.colors[077][DEVICE_RED], 0765);
	CHECK_EQUAL(device.colors[077][DEVICE_GREEN], 0765);
	CHECK_EQUAL(device.colors[077][DEVICE_BLUE], 0765);
}

/* Set the device up for drawing as TVRTLE and SPIRO do. */
static void
start_color_writes(void)
{
	int plane;

	device_init(&device);
	connect_planes();
	for (plane = 0; plane < DEVICE_PLANES; plane++) {
		write_word(TVSEL, plane);
		write_word(TVCNSL, (plane + 1) << 13);
	}
	write_word(TVINCR, TVCLRW);
}

/* Assumption 14.  The color number n stands for bit n - 1 of the color. */
static void
test_color_write(void)
{
	int color;

	start_color_writes();
	for (color = 0; color < 16; color++) {
		write_word(TVSEL, color);
		write_word(TVMSK, (uint16_t)~(0100000 >> color));
		write_word(TVRWIN, 0177777);
	}
	for (color = 0; color < 16; color++)
		CHECK_EQUAL(device_slot(&device, color, 0), color);

	/* The planes hold the bits inverted. */
	CHECK_EQUAL(device.memory[0][0], 0125252);
	CHECK_EQUAL(device.memory[3][0], 0177400);
}

/* Assumption 6.  Points that are 0 in the data keep their color. */
static void
test_color_write_zeros(void)
{
	start_color_writes();
	write_word(TVSEL, 5);
	write_word(TVRWIN, 0177777);
	write_word(TVSEL, 012);
	write_word(TVRWIN, 0040000);
	CHECK_EQUAL(device_slot(&device, 0, 0), 5);
	CHECK_EQUAL(device_slot(&device, 1, 0), 012);
	CHECK_EQUAL(device_slot(&device, 2, 0), 5);
}

/* Assumption 7.  A plane with the color number 0 takes no part in color writes. */
static void
test_color_number_zero(void)
{
	start_color_writes();
	write_word(TVSEL, 2);
	write_word(TVCNSL, 0);
	write_word(TVSEL, 0);
	write_word(TVRWIN, 0177777);
	CHECK_EQUAL(device.memory[1][0], 0177777);
	CHECK_EQUAL(device.memory[2][0], 0);
}

static void
test_color_block(void)
{
	start_color_writes();
	write_word(TVINCR, TVCLRW | 1);
	write_word(TVSEL, 7);
	write_word(TVRWIN, 0177777);
	write_word(TVWC, 0);
	CHECK_EQUAL(device_slot(&device, 0, 0), 7);
	CHECK_EQUAL(device_slot(&device, DEVICE_WIDTH - 1, DEVICE_HEIGHT - 1), 7);
}

/* The highest bit of a word is the leftmost point. */
static void
test_points(void)
{
	device_init(&device);
	connect_planes();
	device.memory[0][DEVICE_LINE_WORDS + 1] = 0040000;
	CHECK_EQUAL(device_slot(&device, 16, 1), 017);
	CHECK_EQUAL(device_slot(&device, 17, 1), 016);
	CHECK_EQUAL(device_slot(&device, 18, 1), 017);
}

/* Assumption 11.  TVREV undoes the inversion, as FTV needs it. */
static void
test_reversed_planes(void)
{
	int plane;

	device_init(&device);
	connect_planes();
	for (plane = 0; plane < DEVICE_PLANES; plane++) {
		write_word(TVSEL, plane);
		write_word(TVCNSL, TVREV);
	}
	write_word(TVSEL, 3);
	write_word(TVRWIN, 0100000);
	CHECK_EQUAL(device_slot(&device, 0, 0), 010);
	CHECK_EQUAL(device_slot(&device, 1, 0), 0);
}

/* A line has 9 words of 64 bits.
 * Assumption 12.  The last line is followed by the first. */
static void
test_scroll(void)
{
	device_init(&device);
	connect_planes();
	device.memory[0][0] = 0100000;
	device.memory[0][DEVICE_LINE_WORDS] = 0040000;
	write_word(TVCNSL, 9);
	CHECK_EQUAL(device_slot(&device, 1, 0), 016);
	CHECK_EQUAL(device_slot(&device, 0, DEVICE_HEIGHT - 1), 016);
}

/* Any plane can drive any input of the color map.  NLOGO uses the planes that
 * are free. */
static void
test_video_switch(void)
{
	device_init(&device);
	device.memory[2][0] = 0077777;
	device.memory[3][0] = 0137777;
	connect(0, 3);
	connect(5, 2);
	CHECK_EQUAL(device_slot(&device, 0, 0), 040);
	CHECK_EQUAL(device_slot(&device, 1, 0), 001);

	/* Other outputs don't change the color map. */
	write_word(VIDSW, (VIDSW_MAP - 1) << 8 | 2);
	write_word(VIDSW, (VIDSW_MAP + DEVICE_MAP_INPUTS) << 8 | 2);
	CHECK_EQUAL(device_slot(&device, 0, 0), 040);
}

/* Assumption 15.  A blank input of the color map counts as 0. */
static void
test_blank_inputs(void)
{
	device_init(&device);
	CHECK_EQUAL(device_slot(&device, 0, 0), 0);
	connect_planes();
	CHECK_EQUAL(device_slot(&device, 0, 0), 017);
	connect(1, VIDSW_BLANK);
	CHECK_EQUAL(device_slot(&device, 0, 0), 015);
}

enum {
	WINDOW = 0660000,	/* where the programs put the memory window */
	WINDOW_SETTING = 035400	/* what they write to TVSHR for it */
};

static void
test_window(void)
{
	device_init(&device);
	write_word(TVSHR, WINDOW_SETTING);
	write_word(TVSEL, 2);
	write_word(WINDOW + 2, 0123456);
	write_word(WINDOW + 077776, 0065432);
	CHECK_EQUAL(device.memory[2][1], 0123456);
	CHECK_EQUAL(device.memory[2][DEVICE_PLANE_WORDS - 1], 0065432);
	CHECK_EQUAL(read_word(WINDOW + 2), 0123456);
	write_word(TVSEL, 1);
	CHECK_EQUAL(read_word(WINDOW + 2), 0);
}

static void
test_window_limits(void)
{
	uint16_t data;

	device_init(&device);
	write_word(TVSHR, WINDOW_SETTING);
	CHECK_EQUAL(device_read(&device, WINDOW - 2, &data), false);
	CHECK_EQUAL(device_read(&device, WINDOW + 1, &data), false);
	CHECK_EQUAL(device_read(&device, WINDOW + 0100000, &data), false);

	/* The window can be elsewhere. */
	write_word(TVSHR, TVAMAP | 1 << 8);
	CHECK_EQUAL(device_write(&device, 020000, 0123456), true);
	CHECK_EQUAL(device.memory[0][0], 0123456);
	CHECK_EQUAL(device_read(&device, WINDOW, &data), false);

	/* Assumption 16.  Without TVAMAP there is no window. */
	write_word(TVSHR, WINDOW_SETTING & ~TVAMAP);
	CHECK_EQUAL(device_read(&device, WINDOW, &data), false);
	CHECK_EQUAL(device_write(&device, WINDOW, 0), false);
}

/* Assumption 17.  Writes through the window use mode, shift and mask, and
 * leave TVRADR alone. */
static void
test_window_combines(void)
{
	device_init(&device);
	device.memory[0][0] = 0000001;
	write_word(TVSHR, WINDOW_SETTING | 4);
	write_word(TVSEL, TVXOR);
	write_word(TVMSK, 0177400);
	write_word(TVINCR, 1);
	write_word(TVRADR, 0100);
	write_word(WINDOW, 0000021);
	CHECK_EQUAL(device.memory[0][0], 0000021);
	CHECK_EQUAL(read_word(TVRADR), 0100);
}

/* Assumption 18.  In color write mode, reading gives the plane whose number is
 * in TVSEL. */
static void
test_window_read_in_color(void)
{
	start_color_writes();
	write_word(TVSHR, WINDOW_SETTING);
	device.memory[2][0] = 0123456;
	write_word(TVSEL, 2);
	CHECK_EQUAL(read_word(WINDOW), 0123456);
}

/* LLOGO clears the screen in this way. */
static void
test_clear_through_window(void)
{
	uint32_t offset;

	start_color_writes();
	write_word(TVSHR, WINDOW_SETTING);
	write_word(TVSEL, TVMOV | 5);
	for (offset = 0; offset < 0100000; offset += 2)
		write_word(WINDOW + offset, 0177777);
	CHECK_EQUAL(device_slot(&device, 0, 0), 5);
	CHECK_EQUAL(device_slot(&device, DEVICE_WIDTH - 1, DEVICE_HEIGHT - 1), 5);
	CHECK_EQUAL(count_words(0), DEVICE_PLANE_WORDS);
}

static bool
is_noted(int number)
{
	return device.assumptions >> number & 1;
}

/* A program that stays with what TVRTLE does when it draws lines depends on
 * none of the doubtful assumptions. */
static void
test_nothing_noted(void)
{
	start_color_writes();
	write_word(TVSHR, WINDOW_SETTING);
	write_word(TVINCR, TVOFLO | TVCLRW | DEVICE_LINE_WORDS);
	write_word(TVSEL, TVMOV | 5);
	write_word(TVMSK, 0177776);
	write_word(TVRWIN, 1);
	write_word(TVWC, (uint16_t)-5);
	write_word(WINDOW, 0177777);
	CHECK_EQUAL(device.assumptions, 0);
}

static void
test_noted_assumptions(void)
{
	start_color_writes();
	write_word(TVRWIN, 1);
	CHECK_EQUAL(is_noted(6), true);
	CHECK_EQUAL(is_noted(8), false);
	write_word(TVSEL, TVXOR | 5);
	write_word(TVSHR, WINDOW_SETTING | 1);
	write_word(TVRWIN, 0177777);
	CHECK_EQUAL(is_noted(5), true);
	CHECK_EQUAL(is_noted(8), true);
	read_word(WINDOW);
	CHECK_EQUAL(is_noted(4), true);
	CHECK_EQUAL(is_noted(18), true);
	write_word(TVCNSL, 1);
	CHECK_EQUAL(is_noted(12), true);
	write_word(TVINCR, TVOFLO | TVCLRW | 1);
	write_word(TVRADR, 077656);
	write_word(TVRWIN, 0);
	CHECK_EQUAL(is_noted(9), true);
	write_word(TVWC, 0100000);
	CHECK_EQUAL(is_noted(10), true);
	write_word(TVSEL, 0);
	write_word(TVCNSL, 0);
	write_word(TVRWIN, 0);
	CHECK_EQUAL(is_noted(7), true);
}

int
main(void)
{
	test_registers();
	test_other_addresses();
	test_console_register();
	test_reset();
	test_planes();
	test_write_modes();
	test_mask();
	test_shift();
	test_increment();
	test_wraparound();
	test_block();
	test_block_combines();
	test_block_fills_memory();
	test_block_wraps();
	test_color_map();
	test_color_write();
	test_color_write_zeros();
	test_color_number_zero();
	test_color_block();
	test_points();
	test_reversed_planes();
	test_scroll();
	test_video_switch();
	test_blank_inputs();
	test_window();
	test_window_limits();
	test_window_combines();
	test_window_read_in_color();
	test_clear_through_window();
	test_nothing_noted();
	test_noted_assumptions();
	return check_result();
}
