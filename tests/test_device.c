/* Tests of the registers and of writing to the picture memory.
 *
 * A comment "Assumed" marks rules that the sources don't prove.
 * doc/hardware.md gives the reasons. */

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

/* Assumed.  A reset clears the registers, with all of TVINCR, and keeps the
 * picture. */
static void
test_reset(void)
{
	device_init(&device);
	write_word(TVRWIN, 0123456);
	write_word(TVMSK, 0177777);
	write_word(TVSHR, 035400);
	write_word(TVINCR, 0177774);
	CHECK_EQUAL(read_word(TVINCR), 0);
	CHECK_EQUAL(read_word(TVMSK), 0);
	CHECK_EQUAL(read_word(TVSHR), 0);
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

	/* Assumed.  Other planes don't exist. */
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

/* Assumed.  The shift is a rotation to the left, and the mask applies to the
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

	/* Assumed.  Reading leaves the address alone. */
	write_word(TVRADR, 2);
	read_word(TVRWIN);
	CHECK_EQUAL(read_word(TVRADR), 2);
}

/* Assumed.  The picture ends after 454 lines, and only TVOFLO makes the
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

/* Assumed.  A block with TVOFLO goes on at the top of the picture. */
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
	return check_result();
}
