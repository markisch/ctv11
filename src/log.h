/* A log of what the PDP-10 does with the device. */

#ifndef LOG_H
#define LOG_H

#include "device.h"

#include <stddef.h>
#include <stdio.h>

enum {
	LOG_LINE_MAX = 64
};

typedef struct Access {
	bool is_write;
	uint32_t address;
	uint16_t data;
	bool done;		/* false if the device has no such address */
} Access;

/* Describe an access in a line of text, with the name of the register and the
 * data in octal. */
void log_format(char line[LOG_LINE_MAX], const Access *access);

/* Print an access, and the assumptions that the device has used for the first
 * time.  doc/hardware.md lists the assumptions. */
void log_access(FILE *out, const Access *access, Device *device);

#endif
