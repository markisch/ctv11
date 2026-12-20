/* The window that shows the picture.
 *
 * Keys in the window:
 *
 *   S      save the picture as a PNG file in the current directory
 *   F11    switch between window and full screen */

#ifndef WINDOW_H
#define WINDOW_H

#include "device.h"

/* Open the window.  Each point of the picture takes scale by scale points of
 * the screen.  On failure, print the reason and return false. */
bool window_open(int scale);
void window_close(void);

/* Show in the title whether there is a connection to the PDP-10. */
void window_set_connected(bool connected);

/* Handle the keys, and draw the picture if it has changed since the last
 * call.  Call this often.  It does nothing if the last time was only a moment
 * ago.  The result is false when the user has closed the window. */
bool window_update(const Device *device, bool changed);

#endif
