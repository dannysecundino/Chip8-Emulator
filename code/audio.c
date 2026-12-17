#include "audio.h"
#include <string.h>
#include <stdio.h>

#define SAMPLE_RATE 44100
#define FREQUENCY   440.0   // Lá 440 Hz
#define AMPLITUDE   3000    // volume (máx. 32767), baixo para não estourar o ouvido
#define RAMP_STEP   0.002   // quanto o volume sobe/desce por amostra

// Roda numa thread própria do SDL, então só mexe no que é do Audio
static void audio_callback(void *userdata, Uint8 *stream, int len) {
    Audio *audio = (Audio *)userdata;
    int16_t *out = (int16_t *)stream;
    int samples = len / (int)sizeof(int16_t);

    double target = audio->beeping ? 1.0 : 0.0;
    double step   = FREQUENCY / SAMPLE_RATE;

    for (int i = 0; i < samples; i++) {
        // Suaviza a entrada e a saída do som (sem "click")
        if (audio->gain < target)
            audio->gain = (audio->gain + RAMP_STEP > target) ? target : audio->gain + RAMP_STEP;
        else if (audio->gain > target)
            audio->gain = (audio->gain - RAMP_STEP < target) ? target : audio->gain - RAMP_STEP;

        // Onda quadrada
        int16_t value = (audio->phase < 0.5) ? AMPLITUDE : -AMPLITUDE;
        out[i] = (int16_t)(value * audio->gain);

        audio->phase += step;
        if (audio->phase >= 1.0)
            audio->phase -= 1.0;
    }
}

int audio_init(Audio *audio) {
    memset(audio, 0, sizeof(*audio));

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "SDL_InitSubSystem(AUDIO) error: %s\n", SDL_GetError());
        return -1;
    }

    SDL_AudioSpec want;
    SDL_zero(want);
    want.freq     = SAMPLE_RATE;
    want.format   = AUDIO_S16SYS;
    want.channels = 1;
    want.samples  = 512;
    want.callback = audio_callback;
    want.userdata = audio;

    audio->device = SDL_OpenAudioDevice(NULL, 0, &want, &audio->spec, 0);
    if (audio->device == 0) {
        fprintf(stderr, "SDL_OpenAudioDevice error: %s\n", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return -1;
    }

    SDL_PauseAudioDevice(audio->device, 0); // começa a puxar amostras (em silêncio)
    return 0;
}

void audio_set_beep(Audio *audio, int on) {
    audio->beeping = on ? 1 : 0;
}

void audio_destroy(Audio *audio) {
    if (audio->device) {
        SDL_CloseAudioDevice(audio->device);
        audio->device = 0;
    }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}