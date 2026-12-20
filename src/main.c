/* ctv11, an emulator of the Color TV of the MIT Logo Group. */

#include "device.h"
#include "net.h"
#include "ten11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Times in milliseconds */
enum {
	CONNECT_TIMEOUT = 500,	/* for one try to connect */
	RETRY_TIME = 1000,	/* between two tries */
	WAIT_TIME = 100		/* for messages */
};

typedef struct Options {
	const char *host;	/* computer that runs the PDP-10 */
	int port;		/* port of the PDP-11 with the Color TV */
} Options;

static const Options default_options = { "127.0.0.1", 10014 };

static Device device;

static void
usage(FILE *out)
{
	fprintf(out, "usage: ctv11 [-h] [-p port] [host]\n");
	fprintf(out, "  -h       show this help\n");
	fprintf(out, "  -p port  port of unibus 4 of the PDP-10, default %d\n",
	        default_options.port);
	fprintf(out, "  host     computer that runs the PDP-10, default %s\n",
	        default_options.host);
}

static void
bad_usage(void)
{
	usage(stderr);
	exit(EXIT_FAILURE);
}

static int
parse_port(const char *text)
{
	char *end;
	long port = strtol(text, &end, 10);

	if (end == text || *end != '\0' || port < 1 || port > 65535)
		bad_usage();
	return (int)port;
}

static Options
parse_options(int argc, char *argv[])
{
	Options options = default_options;
	int i;

	for (i = 1; i < argc && argv[i][0] == '-'; i++) {
		if (strcmp(argv[i], "-h") == 0) {
			usage(stdout);
			exit(EXIT_SUCCESS);
		} else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
			options.port = parse_port(argv[++i]);
		} else {
			bad_usage();
		}
	}
	if (i < argc)
		options.host = argv[i++];
	if (i < argc)
		bad_usage();
	return options;
}

static void
report(const char *text)
{
	printf("%s\n", text);
	fflush(stdout);
}

static void
pause_before_retry(void)
{
	const Socket none = NO_SOCKET;
	bool ready;

	net_wait(&none, &ready, 1, RETRY_TIME);
}

/* Try to connect until the PDP-10 answers. */
static Socket
connect_to_pdp10(const Options *options)
{
	Socket connection;

	printf("waiting for the PDP-10 at %s, port %d\n", options->host, options->port);
	fflush(stdout);
	for (;;) {
		connection = net_connect(options->host, options->port, CONNECT_TIMEOUT);
		if (connection != NO_SOCKET)
			break;
		pause_before_retry();
	}
	report("connected");
	return connection;
}

/* Answer messages until the connection ends. */
static void
serve(Socket connection)
{
	Ten11Result result = TEN11_OK;
	Ten11 ten11;
	bool ready;

	ten11_init(&ten11);
	while (result == TEN11_OK) {
		net_wait(&connection, &ready, 1, WAIT_TIME);
		if (ready)
			result = ten11_receive(&ten11, &device, connection);
	}
	if (result == TEN11_BAD_MESSAGE)
		report("connection closed, it is not from a PDP-10");
	else
		report("connection lost");
}

int
main(int argc, char *argv[])
{
	Options options = parse_options(argc, argv);

	if (!net_start()) {
		fprintf(stderr, "ctv11: the network is not available\n");
		return EXIT_FAILURE;
	}
	device_init(&device);

	/* The device keeps its picture when the connection is lost. */
	for (;;) {
		Socket connection = connect_to_pdp10(&options);

		serve(connection);
		net_close(connection);
		pause_before_retry();
	}
}
