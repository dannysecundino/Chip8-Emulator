#ifndef AUDIO_H
#define AUDIO_H

#include <SDL2/SDL.h>

typedef struct {
    SDL_AudioDeviceID device;
    SDL_AudioSpec     spec;
    volatile int      beeping;   // aim: 1 if sound_timer > 0, 0 otherwise
    double            phase;     // current phase of the square wave (0.0 to 1.0)
    double            gain;      // current gain (0.0 to 1.0), smoothly ramps up/down to avoid clicks
} Audio;

// Inicializa o subsistema de áudio do SDL e abre um dispositivo de áudio
int audio_init(Audio *audio);

// Set the beep state (call once per frame with sound_timer > 0)
void audio_set_beep(Audio *audio, int on);

void audio_destroy(Audio *audio);

#endif