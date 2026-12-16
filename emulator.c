#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
// #include <assert.h> // tests

#define MEMORY_SIZE 4096
#define STACK_SIZE 16
#define DISPLAY_WIDTH 64
#define DISPLAY_HEIGHT 32

/*
This code is a C implementation of an CHIP-8 emulator.
It is designed to interpret and execute CHIP-8 programs,
which are typically small games or applications.
The emulator handles the CHIP-8 instruction set, memory management,
input handling, and display rendering.
*/

typedef struct{
    // RAM memory
    uint8_t memory[MEMORY_SIZE];

    // "Register File"
    uint8_t V[16]; // V0-VF (VF also acts as a flag register)
    uint16_t I;         // used to store memory addresses, so only the lowest (rightmost) 12 bits are usually used
    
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
        case 0xD:
            
            break;
        case 0xE:
            switch (decoded.kk) {
                case 0x9E: // EX9E - SKP Vx
                    if (chip8->keyboard[chip8->V[decoded.x]])
                        chip8->PC += 2; // Skip next instruction
                    break;

                case 0xA1: // EXA1 - SKNP Vx
                    if (!chip8->keyboard[chip8->V[decoded.x]])
                        chip8->PC += 2; // Skip next instruction
                    break;

                default:
                    // Invalid opcode
                    break;
            }
            break;
        case 0xF:
            break;
        default:
            // Invalid opcode
            break;
    }
}

// main (tests)
int main(void) {
    return 0;
}