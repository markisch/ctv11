/* Messages from the 10-11 interface, see ten11.h. */

#include "ten11.h"

enum {
	LENGTH_BYTES = 2
};

/* First byte of a message or an answer */
enum {
	WRITE = 1,
	READ = 2,
	DONE = 3,
	TIMEOUT = 5
};

void
ten11_init(Ten11 *ten11)
{
	ten11->count = 0;
}

static bool
send_answer(Socket connection, uint8_t type)
{
	const uint8_t answer[] = { 0, 1, type };

	return net_send(connection, answer, sizeof answer);
}

static bool
send_data(Socket connection, uint16_t data)
{
	const uint8_t answer[] = { 0, 3, DONE, (uint8_t)(data >> 8), (uint8_t)data };

	return net_send(connection, answer, sizeof answer);
}

/* Do what a complete message says. */
static Ten11Result
handle_message(const uint8_t *message, size_t length, Device *device, Socket connection)
{
	uint32_t address;
	uint16_t data;
	bool sent;

	if (length < 4)
		return TEN11_BAD_MESSAGE;
	address = (uint32_t)message[1] << 16 | (uint32_t)message[2] << 8 | message[3];
	if (message[0] == WRITE && length == 6) {
		data = (uint16_t)(message[4] << 8 | message[5]);
		if (device_write(device, address, data))
			sent = send_answer(connection, DONE);
		else
			sent = send_answer(connection, TIMEOUT);
	} else if (message[0] == READ && length == 4) {
		if (device_read(device, address, &data))
			sent = send_data(connection, data);
		else
			sent = send_answer(connection, TIMEOUT);
	} else {
		return TEN11_BAD_MESSAGE;
	}
	return sent ? TEN11_OK : TEN11_ENDED;
}

Ten11Result
ten11_receive(Ten11 *ten11, Device *device, Socket connection)
{
	size_t wanted = LENGTH_BYTES;
	size_t length = 0;
	size_t received;

	if (ten11->count >= LENGTH_BYTES) {
		length = (size_t)(ten11->buffer[0] << 8 | ten11->buffer[1]);
		wanted += length;
	}
	received = net_receive(connection, ten11->buffer + ten11->count,
	                       wanted - ten11->count);
	if (received == 0)
		return TEN11_ENDED;
	ten11->count += received;
	if (ten11->count < wanted)
		return TEN11_OK;
	if (length == 0) {
		/* The length is complete, and the rest follows. */
		length = (size_t)(ten11->buffer[0] << 8 | ten11->buffer[1]);
		if (length == 0 || length > TEN11_MESSAGE_MAX)
			return TEN11_BAD_MESSAGE;
		return TEN11_OK;
	}
	ten11->count = 0;
	return handle_message(ten11->buffer + LENGTH_BYTES, length, device, connection);
}
