#ifndef CHIP8_H
#define CHIP8_H

#include <stdint.h>

#define MEMORY_SIZE    4096
#define STACK_SIZE     16
#define DISPLAY_WIDTH  64
#define DISPLAY_HEIGHT 32

typedef struct {
    // RAM memory
    uint8_t memory[MEMORY_SIZE];

    // "Register File"
    uint8_t V[16];      // V0-VF (VF also acts as a flag register)
    uint16_t I;         // memory addresses, only the lowest 12 bits are usually used

    uint16_t PC;        // Program Counter
    uint8_t SP;         // Stack Pointer

    uint8_t delay_timer;
    uint8_t sound_timer;

    // Stack
    uint16_t stack[STACK_SIZE];

    // Peripherals
    uint8_t keyboard[16];
    uint8_t display[DISPLAY_WIDTH * DISPLAY_HEIGHT];
} Chip8;

typedef struct {
    uint8_t type;
    uint8_t x;
    uint8_t y;
    uint8_t n;
    uint8_t kk;
    uint16_t nnn;
} DecodedOpcode;

void chip8_init(Chip8 *chip8);
int chip8_load_rom(Chip8 *chip8, const char *filename);

uint16_t chip8_fetch(Chip8 *chip8);
DecodedOpcode chip8_decode(uint16_t opcode);
void chip8_execute(Chip8 *chip8, DecodedOpcode decoded);
void chip8_cycle(Chip8 *chip8);
void chip8_update_timers(Chip8 *chip8);

#endif