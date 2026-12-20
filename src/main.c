/* ctv11, an emulator of the Color TV of the MIT Logo Group. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void
usage(FILE *out)
{
	fprintf(out, "usage: ctv11 [-h]\n");
	fprintf(out, "  -h  show this help\n");
}

int
main(int argc, char *argv[])
{
	if (argc == 2 && strcmp(argv[1], "-h") == 0) {
		usage(stdout);
		return EXIT_SUCCESS;
	}
	usage(stderr);
	return EXIT_FAILURE;
}
