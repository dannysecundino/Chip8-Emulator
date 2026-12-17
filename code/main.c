#include <stdio.h>
#include <stdint.h>
#include "chip8.h"
#include "gui.h"
#include "audio.h"

#define WINDOW_SCALE     12   // 64x32 -> 768x384
#define CYCLES_PER_FRAME 10   // ~600 instructions/s at 60 frames/s
#define FRAME_MS         16   // ~60 Hz

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <rom>\n", argv[0]);
        return 1;
    }

    Chip8 chip8;
    chip8_init(&chip8);

    if (chip8_load_rom(&chip8, argv[1]) != 0) {
        fprintf(stderr, "Failed to load ROM: %s\n", argv[1]);
        return 1;
    }

    Gui gui;
    if (gui_init(&gui, "CHIP-8", WINDOW_SCALE) != 0)
        return 1;

    Audio audio;
    if (audio_init(&audio) != 0)
        fprintf(stderr, "Warning: Running without sound.\n"); // it's not fatal

    int running = 1;

    while (running) {
        uint32_t frame_start = SDL_GetTicks();

        // Input (also detects window close / ESC)
        running = gui_process_events(&gui, chip8.keyboard);

        // CPU: run a batch of instructions per frame
        for (int i = 0; i < CYCLES_PER_FRAME; i++)
            chip8_cycle(&chip8);

        // Audio: beep if sound_timer > 0
        audio_set_beep(&audio, chip8.sound_timer > 0);

        // Timers tick at 60 Hz, so once per frame
        chip8_update_timers(&chip8);

        // Video
        gui_draw(&gui, chip8.display);

        // Frame pacing
        uint32_t elapsed = SDL_GetTicks() - frame_start;
        if (elapsed < FRAME_MS)
            SDL_Delay(FRAME_MS - elapsed);
    }

    audio_destroy(&audio);
    gui_destroy(&gui);
    return 0;
}