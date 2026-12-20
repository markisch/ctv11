/* TCP connections, the same for Windows and Unix.
 *
 * The caller sets how long to wait, so a single thread can serve connections
 * and a window.  Only two things can take longer, finding the address of a
 * host name and sending to a computer that has stopped reading. */

#ifndef NET_H
#define NET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef intptr_t Socket;

#define NO_SOCKET ((Socket)-1)

/* Call net_start before and net_stop after all other functions. */
bool net_start(void);
void net_stop(void);

/* Connect to a computer.  Each of its addresses is tried for the given number
 * of milliseconds.  The result is NO_SOCKET if none of them answers.
 * Windows takes about two seconds to notice that nobody listens on a port.  It
 * also tries the IPv6 address of "localhost" first, so there a short timeout
 * helps. */
Socket net_connect(const char *host, int port, int timeout);

/* Wait for connections from the same computer only.  Port 0 chooses a free
 * port, which net_port tells. */
Socket net_listen(int port);
int net_port(Socket socket);

/* Accept a connection on a socket from net_listen that net_wait has found
 * ready. */
Socket net_accept(Socket listener);

/* Wait until a socket is ready for net_receive or net_accept, at most for the
 * given number of milliseconds.  Sockets that are NO_SOCKET are never ready.
 * The result is the number of ready sockets. */
int net_wait(const Socket *sockets, bool *ready, int count, int timeout);

/* Receive what has arrived, at most size bytes.  The result is the number of
 * bytes, or 0 if the connection has ended. */
size_t net_receive(Socket socket, void *buffer, size_t size);

/* Send all of the data.  The result is false if the connection has ended. */
bool net_send(Socket socket, const void *data, size_t size);

void net_close(Socket socket);

#endif
