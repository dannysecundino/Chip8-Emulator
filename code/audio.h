#ifndef AUDIO_H
#define AUDIO_H

#include <SDL2/SDL.h>

typedef struct {
    SDL_AudioDeviceID device;
    SDL_AudioSpec     spec;
    volatile int      beeping;   // alvo: 1 = tocar, 0 = silêncio
    double            phase;     // fase da onda quadrada (0.0 a 1.0)
    double            gain;      // volume atual, suavizado para evitar estalos
} Audio;

// Abre o dispositivo de áudio. Retorna 0 em sucesso, -1 em falha.
int audio_init(Audio *audio);

// Liga ou desliga o beep (chame uma vez por frame com sound_timer > 0)
void audio_set_beep(Audio *audio, int on);

void audio_destroy(Audio *audio);

#endif