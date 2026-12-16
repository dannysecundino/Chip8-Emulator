#ifndef GUI_H
#define GUI_H

#include <stdint.h>
#include <SDL2/SDL.h>

#define GUI_DISPLAY_WIDTH  64
#define GUI_DISPLAY_HEIGHT 32

typedef struct {
    SDL_Window   *window;
    SDL_Renderer *renderer;
    SDL_Texture  *texture;
    uint32_t      pixels[GUI_DISPLAY_WIDTH * GUI_DISPLAY_HEIGHT];
} Gui;

// Create window, renderer and texture. Returns 0 on success, -1 on failure.
// scale = size of each CHIP-8 pixel on screen (e.g. 10 -> 640x320 window)
int gui_init(Gui *gui, const char *title, int scale);

// Free all SDL resources
void gui_destroy(Gui *gui);

// Render the 64x32 display buffer (0 = off, nonzero = on)
void gui_draw(Gui *gui, const uint8_t *display);

// Poll SDL events and update the 16-key keyboard state.
// Returns 0 when the user asks to quit (window closed or ESC), 1 otherwise.
int gui_process_events(Gui *gui, uint8_t *keyboard);

#endif