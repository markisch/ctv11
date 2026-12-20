/* Test of the lines in the log. */

#include "check.h"
#include "log.h"

#include <string.h>

static void
check_line(bool is_write, uint32_t address, uint16_t data, bool done, const char *expected)
{
	Access access = { is_write, address, data, done };
	char line[LOG_LINE_MAX];

	log_format(line, &access);
	if (strcmp(line, expected) != 0)
		fprintf(stderr, "\"%s\" should be \"%s\"\n", line, expected);
	CHECK_EQUAL(strcmp(line, expected) == 0, true);
}

int
main(void)
{
	check_line(true, TVRADR, 0012345, true, "write TVRADR 012345");
	check_line(false, TVWC, 0, true, "read  TVWC   000000");
	check_line(true, 0660002, 0177777, true, "write 660002 177777");
	check_line(false, 0764110, 0, false, "read  764110 no such address");
	return check_result();
}
