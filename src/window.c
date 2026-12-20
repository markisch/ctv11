/* The window that shows the picture, see window.h. */

#include "window.h"
#include "picture.h"

/* The program has an ordinary main function on all systems. */
#define SDL_MAIN_HANDLED
#include <SDL.h>

#include <stdio.h>
#include <time.h>

enum {
	UPDATE_TIME = 33,	/* milliseconds between two updates */
	ROW_BYTES = 3 * DEVICE_WIDTH
};

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static uint8_t rgb[PICTURE_RGB_BYTES];
static bool needs_drawing;
static Uint32 last_update;

static void
report_error(void)
{
	fprintf(stderr, "ctv11: can't open a window: %s\n", SDL_GetError());
}

bool
window_open(int scale)
{
	SDL_SetMainReady();
	if (SDL_Init(SDL_INIT_VIDEO) != 0) {
		report_error();
		return false;
	}
	/* Without smoothing, stripes look uneven in most sizes of the window. */
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
	window = SDL_CreateWindow("", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
	                          scale * DEVICE_WIDTH, scale * DEVICE_HEIGHT,
	                          SDL_WINDOW_RESIZABLE);
	if (window != NULL)
		renderer = SDL_CreateRenderer(window, -1, 0);
	if (renderer != NULL)
		texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24,
		                            SDL_TEXTUREACCESS_STREAMING,
		                            DEVICE_WIDTH, DEVICE_HEIGHT);
	/* In a window of another shape, the picture keeps its proportions. */
	if (texture == NULL
	    || SDL_RenderSetLogicalSize(renderer, DEVICE_WIDTH, DEVICE_HEIGHT) != 0) {
		report_error();
		window_close();
		return false;
	}
	window_set_connected(false);
	needs_drawing = true;
	last_update = SDL_GetTicks();
	return true;
}

void
window_close(void)
{
	if (texture != NULL)
		SDL_DestroyTexture(texture);
	if (renderer != NULL)
		SDL_DestroyRenderer(renderer);
	if (window != NULL)
		SDL_DestroyWindow(window);
	SDL_Quit();
}

void
window_set_connected(bool connected)
{
	SDL_SetWindowTitle(window, connected ? "Color TV" : "Color TV (waiting for the PDP-10)");
}

static void
save_picture(const Device *device)
{
	char name[64];
	time_t now = time(NULL);

	strftime(name, sizeof name, "ctv11-%Y%m%d-%H%M%S.png", localtime(&now));
	if (picture_save_png(device, name))
		printf("saved %s\n", name);
	fflush(stdout);
}

static void
toggle_full_screen(void)
{
	bool full = SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP;

	SDL_SetWindowFullscreen(window, full ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}

static void
draw(const Device *device)
{
	picture_rgb(device, rgb);
	SDL_UpdateTexture(texture, NULL, rgb, ROW_BYTES);
	SDL_RenderClear(renderer);
	SDL_RenderCopy(renderer, texture, NULL, NULL);
	SDL_RenderPresent(renderer);
}

bool
window_update(const Device *device, bool changed)
{
	Uint32 now = SDL_GetTicks();
	SDL_Event event;

	if (changed)
		needs_drawing = true;
	if (now - last_update < UPDATE_TIME)
		return true;
	last_update = now;
	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_QUIT)
			return false;
		if (event.type == SDL_WINDOWEVENT)
			needs_drawing = true;
		if (event.type != SDL_KEYDOWN || event.key.repeat)
			continue;
		if (event.key.keysym.sym == SDLK_s)
			save_picture(device);
		else if (event.key.keysym.sym == SDLK_F11)
			toggle_full_screen();
	}
	if (needs_drawing) {
		needs_drawing = false;
		draw(device);
	}
	return true;
}
