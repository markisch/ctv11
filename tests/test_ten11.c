/* Test of the messages.  The program plays the part of the PDP-10 and sends
 * them to itself. */

#include "check.h"
#include "ten11.h"

#include <string.h>

static Device device;
static Ten11 ten11;
static Socket pdp10, pdp11;	/* the two ends of the connection */

static bool
is_ready(Socket socket, int timeout)
{
	bool ready;

	net_wait(&socket, &ready, 1, timeout);
	return ready;
}

static void
start(void)
{
	Socket listener = net_listen(0);

	pdp10 = net_connect("127.0.0.1", net_port(listener), 5000);
	CHECK_EQUAL(is_ready(listener, 5000), true);
	pdp11 = net_accept(listener);
	net_close(listener);
	device_init(&device);
	ten11_init(&ten11, NULL);
}

static void
stop(void)
{
	net_close(pdp10);
	net_close(pdp11);
}

/* Let the PDP-11 handle all that has arrived. */
static Ten11Result
run(void)
{
	Ten11Result result = TEN11_OK;

	while (result == TEN11_OK && is_ready(pdp11, 100))
		result = ten11_receive(&ten11, &device, pdp11);
	return result;
}

static void
check_answer(const char *expected, size_t size, int line)
{
	char answer[16];
	size_t count = 0;

	while (count < sizeof answer && is_ready(pdp10, count < size ? 5000 : 0)) {
		size_t more = net_receive(pdp10, answer + count, sizeof answer - count);

		if (more == 0)
			break;
		count += more;
	}
	if (count != size || memcmp(answer, expected, size) != 0) {
		fprintf(stderr, "%s:%d: wrong answer\n", __FILE__, line);
		check_failures++;
	}
}

/* Both take a string constant, without its final 0. */
#define SEND(text) CHECK_EQUAL(net_send(pdp10, text, sizeof text - 1), true)
#define CHECK_ANSWER(text) check_answer(text, sizeof text - 1, __LINE__)

/* The address of TVRADR, 764144, is 3E864 in hexadecimal. */
static void
test_write_and_read(void)
{
	start();
	SEND("\0\6\1\3\xE8\x64\x12\x34");
	CHECK_EQUAL(run(), TEN11_OK);
	CHECK_ANSWER("\0\1\3");
	CHECK_EQUAL(device.tvradr, 0x1234);
	SEND("\0\4\2\3\xE8\x64");
	CHECK_EQUAL(run(), TEN11_OK);
	CHECK_ANSWER("\0\3\3\x12\x34");
	stop();
}

static void
test_no_such_address(void)
{
	start();
	SEND("\0\6\1\0\0\0\x12\x34");
	CHECK_EQUAL(run(), TEN11_OK);
	CHECK_ANSWER("\0\1\5");
	SEND("\0\4\2\0\0\0");
	CHECK_EQUAL(run(), TEN11_OK);
	CHECK_ANSWER("\0\1\5");
	stop();
}

/* The network may split and join messages as it likes. */
static void
test_split_and_joined(void)
{
	start();
	SEND("\0");
	CHECK_EQUAL(run(), TEN11_OK);
	SEND("\6\1\3\xE8");
	CHECK_EQUAL(run(), TEN11_OK);
	CHECK_ANSWER("");
	SEND("\x64\x12\x34" "\0\4\2\3\xE8\x64" "\0\4\2\3\xE8\x64");
	CHECK_EQUAL(run(), TEN11_OK);
	CHECK_ANSWER("\0\1\3" "\0\3\3\x12\x34" "\0\3\3\x12\x34");
	stop();
}

static void
check_bad_message(const char *text, size_t size)
{
	start();
	CHECK_EQUAL(net_send(pdp10, text, size), true);
	CHECK_EQUAL(run(), TEN11_BAD_MESSAGE);
	stop();
}

static void
test_bad_messages(void)
{
	check_bad_message("\0\0", 2);
	check_bad_message("GET / HTTP/1.1", 14);
	check_bad_message("\0\1\1", 3);
	check_bad_message("\0\4\1\3\xE8\x64", 6);
	check_bad_message("\0\4\7\3\xE8\x64", 6);
}

static void
test_end_of_connection(void)
{
	start();
	SEND("\0\6\1");
	CHECK_EQUAL(run(), TEN11_OK);
	net_close(pdp10);
	CHECK_EQUAL(run(), TEN11_ENDED);
	net_close(pdp11);
}

int
main(void)
{
	CHECK_EQUAL(net_start(), true);
	test_write_and_read();
	test_no_such_address();
	test_split_and_joined();
	test_bad_messages();
	test_end_of_connection();
	net_stop();
	return check_result();
}
