#include "gui.h"
#include <string.h>
#include <stdio.h>

#define COLOR_ON  0xFFFFFFFF // white
#define COLOR_OFF 0xFF000000 // black

// Physical key (scancode) -> CHIP-8 key. Using scancodes keeps the layout
// the same regardless of the keyboard layout (QWERTY, ABNT2, AZERTY...).
//
//  Keyboard         CHIP-8
//  1 2 3 4          1 2 3 C
//  Q W E R    ->    4 5 6 D
//  A S D F          7 8 9 E
//  Z X C V          A 0 B F
static int map_key(SDL_Scancode sc) {
    switch (sc) {
        case SDL_SCANCODE_1: return 0x1;
        case SDL_SCANCODE_2: return 0x2;
        case SDL_SCANCODE_3: return 0x3;
        case SDL_SCANCODE_4: return 0xC;

        case SDL_SCANCODE_Q: return 0x4;
        case SDL_SCANCODE_W: return 0x5;
        case SDL_SCANCODE_E: return 0x6;
        case SDL_SCANCODE_R: return 0xD;

        case SDL_SCANCODE_A: return 0x7;
        case SDL_SCANCODE_S: return 0x8;
        case SDL_SCANCODE_D: return 0x9;
        case SDL_SCANCODE_F: return 0xE;

        case SDL_SCANCODE_Z: return 0xA;
        case SDL_SCANCODE_X: return 0x0;
        case SDL_SCANCODE_C: return 0xB;
        case SDL_SCANCODE_V: return 0xF;

        default: return -1;
    }
}

int gui_init(Gui *gui, const char *title, int scale) {
    memset(gui, 0, sizeof(*gui));

    if (scale < 1)
        scale = 1;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init error: %s\n", SDL_GetError());
        return -1;
    }

    gui->window = SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        GUI_DISPLAY_WIDTH * scale, GUI_DISPLAY_HEIGHT * scale,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );
    if (!gui->window) {
        fprintf(stderr, "SDL_CreateWindow error: %s\n", SDL_GetError());
        gui_destroy(gui);
        return -1;
    }

    gui->renderer = SDL_CreateRenderer(gui->window, -1, SDL_RENDERER_ACCELERATED);
    if (!gui->renderer) {
        // fallback to software rendering
        gui->renderer = SDL_CreateRenderer(gui->window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!gui->renderer) {
        fprintf(stderr, "SDL_CreateRenderer error: %s\n", SDL_GetError());
        gui_destroy(gui);
        return -1;
    }

    // Nearest-neighbor scaling keeps pixels sharp
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

    // Keep the 2:1 aspect ratio when the window is resized
    SDL_RenderSetLogicalSize(gui->renderer, GUI_DISPLAY_WIDTH, GUI_DISPLAY_HEIGHT);
    SDL_RenderSetIntegerScale(gui->renderer, SDL_TRUE);

    gui->texture = SDL_CreateTexture(
        gui->renderer,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        GUI_DISPLAY_WIDTH, GUI_DISPLAY_HEIGHT
    );
    if (!gui->texture) {
        fprintf(stderr, "SDL_CreateTexture error: %s\n", SDL_GetError());
        gui_destroy(gui);
        return -1;
    }

    return 0;
}

void gui_destroy(Gui *gui) {
    if (gui->texture)  SDL_DestroyTexture(gui->texture);
    if (gui->renderer) SDL_DestroyRenderer(gui->renderer);
    if (gui->window)   SDL_DestroyWindow(gui->window);

    gui->texture  = NULL;
    gui->renderer = NULL;
    gui->window   = NULL;

    SDL_Quit();
}

void gui_draw(Gui *gui, const uint8_t *display) {
    // Convert 1 byte per pixel into ARGB
    for (int i = 0; i < GUI_DISPLAY_WIDTH * GUI_DISPLAY_HEIGHT; i++)
        gui->pixels[i] = display[i] ? COLOR_ON : COLOR_OFF;

    SDL_UpdateTexture(gui->texture, NULL, gui->pixels,
                      GUI_DISPLAY_WIDTH * sizeof(uint32_t));

    SDL_SetRenderDrawColor(gui->renderer, 0, 0, 0, 255);
    SDL_RenderClear(gui->renderer);
    SDL_RenderCopy(gui->renderer, gui->texture, NULL, NULL);
    SDL_RenderPresent(gui->renderer);
}

int gui_process_events(Gui *gui, uint8_t *keyboard) {
    (void)gui;
    SDL_Event e;

    while (SDL_PollEvent(&e)) {
        switch (e.type) {
            case SDL_QUIT:
                return 0;

            case SDL_KEYDOWN:
                if (e.key.keysym.scancode == SDL_SCANCODE_ESCAPE)
                    return 0;
                if (!e.key.repeat) {
                    int k = map_key(e.key.keysym.scancode);
                    if (k >= 0)
                        keyboard[k] = 1;
                }
                break;

            case SDL_KEYUP: {
                int k = map_key(e.key.keysym.scancode);
                if (k >= 0)
                    keyboard[k] = 0;
                break;
            }

            default:
                break;
        }
    }

    return 1;
}