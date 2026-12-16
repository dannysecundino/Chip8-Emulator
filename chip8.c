#include "chip8.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// CHIP-8 fontset (each character is 5 bytes)
const uint8_t fontset[80] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
    0x20, 0x60, 0x20, 0x20, 0x70, // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
    0x90, 0x90, 0xF0, 0x10, 0x10, // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
    0xF0, 0x10, 0x20, 0x40, 0x40, // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90, // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
    0xF0, 0x80, 0x80, 0x80, 0xF0, // C
    0xE0, 0x90, 0x90, 0x90, 0xE0, // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
    0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

/*
This code is a C implementation of an CHIP-8 emulator.
It is designed to interpret and execute CHIP-8 programs,
which are typically small games or applications.
The emulator handles the CHIP-8 instruction set, memory management,
input handling, and display rendering.
*/

// initialize the chip8 emulator
void chip8_init(Chip8 *chip8){
    // Seed the random number generator
    srand((unsigned int)time(NULL)); 

    // init registers
    memset(chip8->V, 0, sizeof(chip8->V));
    chip8->I = 0x000;

    chip8->PC = 0x200;
    chip8->SP = 0x000;

    chip8->delay_timer = 0x000;
    chip8->sound_timer = 0x000;

    // clear memory and stack
    memset(chip8->memory, 0, sizeof(chip8->memory));
    memcpy(chip8->memory, fontset, sizeof(fontset)); // load fontset into memory

    memset(chip8->stack, 0, sizeof(chip8->stack));

    // clear peripherals
    memset(chip8->keyboard, 0, sizeof(chip8->keyboard));

    memset(chip8->display, 0, sizeof(chip8->display));
}

// load a ROM into the chip8 memory
int chip8_load_rom(Chip8 *chip8, const char *filename) {
    FILE *fptr = fopen(filename, "rb");

    if (fptr == NULL)
        return -1;

    // Get file size
    if (fseek(fptr, 0, SEEK_END) != 0) {
        fclose(fptr);
        return -1;
    }

    long file_size = ftell(fptr);

    if (file_size < 0 || file_size > MEMORY_SIZE - 0x200) {
        fclose(fptr);
        return -1;
    }

    // Return to the beginning
    rewind(fptr);

    // Load ROM into memory
    size_t bytes_read = fread(
        chip8->memory + 0x200,
        1,
        (size_t)file_size,
        fptr
    );

    fclose(fptr);

    if (bytes_read != (size_t)file_size)
        return -1;

    return 0;
}

// fetch-decode-execute cycle
// fetch the next opcode from memory
uint16_t chip8_fetch(Chip8 *chip8){
    // read memory[PC] and memory[PC + 1]
    uint16_t opcode = ((uint16_t)chip8->memory[chip8->PC] << 8) | chip8->memory[chip8->PC + 1];
    chip8->PC += 2; // increment the program counter by 2 to point to the next instruction 
    return opcode;
}

// decode the fetched opcode
DecodedOpcode chip8_decode(uint16_t opcode){
    // hold the decoded values
    DecodedOpcode ret;

    ret.type = (opcode & 0xF000) >> 12;
    ret.x   = (opcode & 0x0F00) >> 8;
    ret.y   = (opcode & 0x00F0) >> 4;
    ret.n   = opcode & 0x000F;
    ret.kk  = opcode & 0x00FF;
    ret.nnn = opcode & 0x0FFF;

    return ret;
}

// execute the decoded opcode
void chip8_execute(Chip8 *chip8, DecodedOpcode decoded){
    switch (decoded.type){
        case 0x0:
            switch (decoded.nnn){
                case 0x0E0: // 00E0 - CLS
                    memset(chip8->display, 0, sizeof(chip8->display));
                    break;

                case 0x0EE: // 00EE - RET
                    if (chip8->SP == 0)
                        break; // Stack underflow
                    chip8->SP--;
                    chip8->PC = chip8->stack[chip8->SP];
                    break;

                default:
                    break;
                }
                break;
        case 0x1:
            chip8->PC = decoded.nnn;
            break;
        case 0x2:
            if (chip8->SP >= STACK_SIZE)
                break; // Stack overflow
            chip8->stack[chip8->SP] = chip8->PC;
            chip8->SP++;
            chip8->PC = decoded.nnn;
            break;
        case 0x3:
            if(chip8->V[decoded.x] == decoded.kk)
                chip8->PC += 2; // Skip next instruction

            break;
        case 0x4:
            if(chip8->V[decoded.x] != decoded.kk)
                chip8->PC += 2; // Skip next instruction

            break;
        case 0x5:
            if (decoded.n == 0) {
                if (chip8->V[decoded.x] == chip8->V[decoded.y])
                    chip8->PC += 2;
            }
            break;
        case 0x6:
            chip8->V[decoded.x] = decoded.kk;
            break;
        case 0x7:
            chip8->V[decoded.x] += decoded.kk;
            break;
        case 0x8:
            switch (decoded.n) {
                case 0x0: // 8XY0 - LD Vx, Vy
                    chip8->V[decoded.x] = chip8->V[decoded.y];
                    break;

                case 0x1: // 8XY1 - OR Vx, Vy
                    chip8->V[decoded.x] |= chip8->V[decoded.y];
                    break;

                case 0x2: // 8XY2 - AND Vx, Vy
                    chip8->V[decoded.x] &= chip8->V[decoded.y];
                    break;

                case 0x3: // 8XY3 - XOR Vx, Vy
                    chip8->V[decoded.x] ^= chip8->V[decoded.y];
                    break;

                case 0x4: { // 8XY4 - ADD Vx, Vy
                    uint16_t sum = (uint16_t)chip8->V[decoded.x]
                                + (uint16_t)chip8->V[decoded.y];

                    chip8->V[decoded.x] = (uint8_t)(sum & 0xFF);
                    chip8->V[0xF] = (sum > 0xFF);
                    break;
                }

                case 0x5: { // 8XY5 - SUB Vx, Vy
                    uint8_t vx = chip8->V[decoded.x];
                    uint8_t vy = chip8->V[decoded.y];

                    chip8->V[decoded.x] = vx - vy;
                    chip8->V[0xF] = (vx > vy);
                    break;
                }

                case 0x6: { // 8XY6 - SHR Vx
                    uint8_t vx = chip8->V[decoded.x];

                    chip8->V[decoded.x] = vx >> 1;
                    chip8->V[0xF] = vx & 0x01;
                    break;
                }

                case 0x7: { // 8XY7 - SUBN Vx, Vy
                    uint8_t vx = chip8->V[decoded.x];
                    uint8_t vy = chip8->V[decoded.y];

                    chip8->V[decoded.x] = vy - vx;
                    chip8->V[0xF] = (vy > vx);
                    break;
                }

                case 0xE: { // 8XYE - SHL Vx
                    uint8_t vx = chip8->V[decoded.x];

                    chip8->V[decoded.x] = (uint8_t)(vx << 1);
                    chip8->V[0xF] = (vx & 0x80) >> 7;
                    break;
                }

                default:
                    // Invalid opcode
                    break;
            }
            break;
        case 0x9: 
            if (decoded.n == 0) {
                // 9XY0 - SNE Vx, Vy
                if (chip8->V[decoded.x] != chip8->V[decoded.y]) {
                    chip8->PC += 2; // Skip next instruction
                }
            }
            break;
        case 0xA:
            chip8->I = decoded.nnn;
            break;
        case 0xB:
            chip8->PC = decoded.nnn + chip8->V[0];
            break;
        case 0xC:
            chip8->V[decoded.x] = ((uint8_t)(rand() % 256)) & decoded.kk;
            break;
        
        case 0xD:{  // DXYN - DRW Vx, Vy, nibble
            uint8_t x = chip8->V[decoded.x] % DISPLAY_WIDTH;
            uint8_t y = chip8->V[decoded.y] % DISPLAY_HEIGHT;

            uint8_t height = decoded.n;
            chip8->V[0xF] = 0;

            for (int row = 0; row < height; row++) {
                uint8_t sprite_byte = chip8->memory[chip8->I + row];

                for (int col = 0; col < 8; col++) {
                    uint8_t sprite_pixel = (sprite_byte >> (7 - col)) & 1;

                    if (sprite_pixel) {
                        int pixel_x = (x + col) % DISPLAY_WIDTH;
                        int pixel_y = (y + row) % DISPLAY_HEIGHT;

                        int index = pixel_y * DISPLAY_WIDTH + pixel_x;

                        if (chip8->display[index] == 1)
                            chip8->V[0xF] = 1;

                        chip8->display[index] ^= 1;
                    }
                }
            }

            break;
        }

        case 0xE:
            switch (decoded.kk) {
                case 0x9E: // EX9E - SKP Vx
                    if (chip8->V[decoded.x] < 16 &&
                        chip8->keyboard[chip8->V[decoded.x]]) {
                        chip8->PC += 2;
                    }
                    break;

                case 0xA1: // EXA1 - SKNP Vx
                    if (chip8->V[decoded.x] < 16 &&
                        !chip8->keyboard[chip8->V[decoded.x]]) {
                        chip8->PC += 2;
                    }
                    break;

                default:
                    // Invalid opcode
                    break;
            }
            break;
        case 0xF:
            switch(decoded.kk) {
                case 0x07: // FX07 - LD Vx, DT
                    chip8->V[decoded.x] = chip8->delay_timer;
                    break;

                case 0x0A: { // FX0A - LD Vx, K
                    int key_pressed = 0;
                    for (int i = 0; i < 16; i++) {
                        if (chip8->keyboard[i]) {
                            chip8->V[decoded.x] = i;
                            key_pressed = 1;
                            break;
                        }
                    }
                    if (!key_pressed) {
                        chip8->PC -= 2; // Repeat this instruction
                    }
                    break;
                }

                case 0x15: // FX15 - LD DT, Vx
                    chip8->delay_timer = chip8->V[decoded.x];
                    break;

                case 0x18: // FX18 - LD ST, Vx
                    chip8->sound_timer = chip8->V[decoded.x];
                    break;

                case 0x1E: // FX1E - ADD I, Vx
                    chip8->I += chip8->V[decoded.x];
                    break;

                case 0x29:
                    if (chip8->V[decoded.x] < 16)
                        chip8->I = chip8->V[decoded.x] * 5;
                    break;

                case 0x33: {
                    if (chip8->I > MEMORY_SIZE - 3)
                        break;

                    uint8_t value = chip8->V[decoded.x];

                    chip8->memory[chip8->I + 2] = value % 10;
                    value /= 10;
                    chip8->memory[chip8->I + 1] = value % 10;
                    value /= 10;
                    chip8->memory[chip8->I] = value % 10;
                    break;
                }

                case 0x55: // FX55 - LD [I], Vx
                    if (chip8->I > MEMORY_SIZE - (decoded.x + 1))
                        break;

                    for (int i = 0; i <= decoded.x; i++)
                        chip8->memory[chip8->I + i] = chip8->V[i];

                    break;

                case 0x65: // FX65 - LD Vx, [I]
                    if (chip8->I > MEMORY_SIZE - (decoded.x + 1))
                        break;

                    for (int i = 0; i <= decoded.x; i++)
                        chip8->V[i] = chip8->memory[chip8->I + i];
                    break;
            }
            break;
        default:
            // Invalid opcode
            break;
    }
}

// cycle fetch-decode-execute
void chip8_cycle(Chip8 *chip8) {
    uint16_t opcode = chip8_fetch(chip8);
    DecodedOpcode decoded = chip8_decode(opcode);
    chip8_execute(chip8, decoded);
}

void chip8_update_timers(Chip8 *chip8) {
    if (chip8->delay_timer > 0)
        chip8->delay_timer--;

    if (chip8->sound_timer > 0) {
        if (chip8->sound_timer == 1) {
            // Beep sound
        }
        chip8->sound_timer--;
    }
}


