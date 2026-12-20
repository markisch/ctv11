/* ctv11, an emulator of the Color TV of the MIT Logo Group. */

#include "device.h"
#include "net.h"
#include "picture.h"
#include "ten11.h"
#include "window.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Times in milliseconds */
enum {
	/* For one try to connect.  The window stands still in this time.  A PDP-10
	 * that takes longer to answer would be too slow anyway. */
	CONNECT_TIMEOUT = 100,
	WAIT_TIME = 10		/* for messages */
};

enum {
	SCALE_MAX = 4,
	PORT_MAX = 65535
};

typedef struct Options {
	const char *host;	/* computer that runs the PDP-10 */
	int port;		/* port of the PDP-11 with the Color TV */
	int picture_port;	/* port to send the picture from, or 0 */
	int scale;		/* size of the window, or 0 for no window */
	bool log;		/* print all accesses to the device */
} Options;

typedef struct Program {
	Options options;
	Device device;
	Socket connection;	/* to the PDP-10 */
	Ten11 ten11;
	time_t last_try;	/* to connect to the PDP-10 */
	Socket listener;	/* for the picture */
} Program;

static const Options default_options = { "127.0.0.1", 10014, 0, 1, false };

static void
usage(FILE *out)
{
	fprintf(out, "usage: ctv11 [-d] [-h] [-i port] [-n] [-p port] [-s scale] [host]\n");
	fprintf(out, "  -d        print every access of the PDP-10 to the Color TV\n");
	fprintf(out, "  -h        show this help\n");
	fprintf(out, "  -i port   send the picture in PPM format to programs that connect\n"
	             "            to this port from the same computer\n");
	fprintf(out, "  -n        open no window\n");
	fprintf(out, "  -p port   port of unibus 4 of the PDP-10, default %d\n",
	        default_options.port);
	fprintf(out, "  -s scale  size of the window, 1 to %d, default %d\n",
	        SCALE_MAX, default_options.scale);
	fprintf(out, "  host      computer that runs the PDP-10, default %s\n",
	        default_options.host);
	fprintf(out, "In the window, S saves the picture and F11 switches to full screen.\n");
}

static void
bad_usage(void)
{
	usage(stderr);
	exit(EXIT_FAILURE);
}

static int
parse_number(const char *text, int max)
{
	char *end;
	long number = strtol(text, &end, 10);

	if (end == text || *end != '\0' || number < 1 || number > max)
		bad_usage();
	return (int)number;
}

static Options
parse_options(int argc, char *argv[])
{
	Options options = default_options;
	int i;

	for (i = 1; i < argc && argv[i][0] == '-'; i++) {
		if (strcmp(argv[i], "-d") == 0) {
			options.log = true;
		} else if (strcmp(argv[i], "-h") == 0) {
			usage(stdout);
			exit(EXIT_SUCCESS);
		} else if (strcmp(argv[i], "-i") == 0 && i + 1 < argc) {
			options.picture_port = parse_number(argv[++i], PORT_MAX);
		} else if (strcmp(argv[i], "-n") == 0) {
			options.scale = 0;
		} else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
			options.port = parse_number(argv[++i], PORT_MAX);
		} else if (strcmp(argv[i], "-s") == 0 && i + 1 < argc) {
			options.scale = parse_number(argv[++i], SCALE_MAX);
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
report_waiting(const Options *options)
{
	printf("waiting for the PDP-10 at %s, port %d\n", options->host, options->port);
	fflush(stdout);
}

static bool
has_window(const Program *program)
{
	return program->options.scale != 0;
}

/* Try to connect to the PDP-10, at most once a second. */
static void
connect_to_pdp10(Program *program)
{
	time_t now = time(NULL);

	if (program->last_try == now)
		return;
	program->last_try = now;
	program->connection = net_connect(program->options.host, program->options.port,
	                                  CONNECT_TIMEOUT);
	if (program->connection == NO_SOCKET)
		return;
	ten11_init(&program->ten11, program->options.log ? stderr : NULL);
	report("connected");
	if (has_window(program))
		window_set_connected(true);
}

/* Receive from the PDP-10.  The device keeps its picture when the connection
 * is lost. */
static void
handle_pdp10(Program *program)
{
	Ten11Result result = ten11_receive(&program->ten11, &program->device,
	                                   program->connection);

	if (result == TEN11_OK)
		return;
	net_close(program->connection);
	program->connection = NO_SOCKET;
	if (result == TEN11_BAD_MESSAGE)
		report("connection closed, it is not from a PDP-10");
	else
		report("connection lost");
	report_waiting(&program->options);
	if (has_window(program))
		window_set_connected(false);
}

/* Send the picture to whoever asks for it by connecting. */
static void
send_picture(Program *program)
{
	static uint8_t ppm[PICTURE_PPM_MAX];
	Socket connection = net_accept(program->listener);

	if (connection == NO_SOCKET)
		return;
	net_send(connection, ppm, picture_ppm(&program->device, ppm));
	net_close(connection);
}

/* Serve the PDP-10 until the user closes the window. */
static void
run(Program *program)
{
	report_waiting(&program->options);
	for (;;) {
		Socket sockets[2];
		bool ready[2];

		if (program->connection == NO_SOCKET)
			connect_to_pdp10(program);
		sockets[0] = program->connection;
		sockets[1] = program->listener;
		net_wait(sockets, ready, 2, WAIT_TIME);
		if (ready[0])
			handle_pdp10(program);
		if (ready[1])
			send_picture(program);
		if (has_window(program) && !window_update(&program->device, ready[0]))
			return;
	}
}

int
main(int argc, char *argv[])
{
	static Program program;

	program.options = parse_options(argc, argv);
	program.connection = NO_SOCKET;
	program.listener = NO_SOCKET;
	program.last_try = (time_t)-1;
	device_init(&program.device);

	if (!net_start()) {
		fprintf(stderr, "ctv11: the network is not available\n");
		return EXIT_FAILURE;
	}
	if (program.options.picture_port != 0) {
		program.listener = net_listen(program.options.picture_port);
		if (program.listener == NO_SOCKET) {
			fprintf(stderr, "ctv11: can't use port %d for the picture\n",
			        program.options.picture_port);
			return EXIT_FAILURE;
		}
	}
	if (has_window(&program) && !window_open(program.options.scale))
		return EXIT_FAILURE;
	run(&program);
	if (has_window(&program))
		window_close();
	net_stop();
	return EXIT_SUCCESS;
}
