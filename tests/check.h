/* A check for the test programs.  A failed check prints its place and is
 * counted, and the test goes on.  main returns check_result(). */

#ifndef CHECK_H
#define CHECK_H

#include <stdio.h>
#include <stdlib.h>

static int check_failures;

#define CHECK_EQUAL(actual, expected) \
	check_equal((actual), (expected), #actual, __FILE__, __LINE__)

static void
check_equal(unsigned long actual, unsigned long expected,
            const char *text, const char *file, int line)
{
	if (actual == expected)
		return;
	fprintf(stderr, "%s:%d: %s is %lo, not %lo (octal)\n",
	        file, line, text, actual, expected);
	check_failures++;
}

static int
check_result(void)
{
	return check_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

#endif
