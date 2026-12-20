/* A log of what the PDP-10 does with the device, see log.h. */

#include "log.h"

static const struct {
	uint32_t address;
	const char *name;
} registers[] = {
	{ LKBB, "LKBB" },
	{ COLORD, "COLORD" },
	{ VIDSW, "VIDSW" },
	{ COLORA, "COLORA" },
	{ TVINCR, "TVINCR" },
	{ TVSEL, "TVSEL" },
	{ TVRADR, "TVRADR" },
	{ TVWC, "TVWC" },
	{ TVDADR, "TVDADR" },
	{ TVSHR, "TVSHR" },
	{ TVMSK, "TVMSK" },
	{ TVDWIN, "TVDWIN" },
	{ TVRWIN, "TVRWIN" },
	{ TVCNSL, "TVCNSL" }
};

void
log_format(char line[LOG_LINE_MAX], const Access *access)
{
	const char *action = access->is_write ? "write" : "read ";
	char place[16];
	size_t i;

	snprintf(place, sizeof place, "%06lo", (unsigned long)access->address);
	for (i = 0; i < sizeof registers / sizeof registers[0]; i++)
		if (registers[i].address == access->address)
			snprintf(place, sizeof place, "%-6s", registers[i].name);
	if (access->done)
		snprintf(line, LOG_LINE_MAX, "%s %s %06o", action, place, access->data);
	else
		snprintf(line, LOG_LINE_MAX, "%s %s no such address", action, place);
}

void
log_access(FILE *out, const Access *access, Device *device)
{
	char line[LOG_LINE_MAX];
	int number;

	log_format(line, access);
	fprintf(out, "%s\n", line);
	for (number = 1; number < 32; number++)
		if (device->new_assumptions & (uint32_t)1 << number)
			fprintf(out, "this is the first use of assumption %d\n", number);
	device->new_assumptions = 0;
}
