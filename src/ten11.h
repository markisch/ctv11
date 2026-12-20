/* Messages from the 10-11 interface, through which the PDP-10 reaches the
 * memory of a PDP-11.  Open SIMH's pdp10-ka sends them over a TCP connection
 * for each PDP-11.
 *
 * All numbers have the high byte first.  Each message begins with its length
 * in 2 bytes, which doesn't count these bytes.  Then follow
 *
 *   write      1, address in 3 bytes, data in 2 bytes
 *   read       2, address in 3 bytes
 *
 * The PDP-10 stops until it gets an answer, which is one of
 *
 *   done       3, and after a read the data in 2 bytes
 *   timeout    5, if no device has the address */

#ifndef TEN11_H
#define TEN11_H

#include "device.h"
#include "net.h"

#include <stdio.h>

enum {
	TEN11_MESSAGE_MAX = 6	/* bytes of the longest message after the length */
};

/* The part of a message that has arrived so far */
typedef struct Ten11 {
	uint8_t buffer[2 + TEN11_MESSAGE_MAX];
	size_t count;
	FILE *log;	/* for a log of all accesses, or NULL */
} Ten11;

typedef enum {
	TEN11_OK,
	TEN11_ENDED,		/* the connection has ended */
	TEN11_BAD_MESSAGE	/* this is not a 10-11 interface */
} Ten11Result;

/* Begin with a new connection.  log can be NULL. */
void ten11_init(Ten11 *ten11, FILE *log);

/* Receive from a connection that net_wait has found ready.  If this completes
 * a message, do what it says and answer it.  After any other result than
 * TEN11_OK, the connection is of no more use. */
Ten11Result ten11_receive(Ten11 *ten11, Device *device, Socket connection);

#endif
