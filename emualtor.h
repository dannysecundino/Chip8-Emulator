#include "emulator.c"


void chip8_init(Chip8 *chip8);
int chip8_load_rom(Chip8 *chip8, const char *filename);


uint16_t chip8_fetch(Chip8 *chip8);
DecodedOpcode chip8_decode(uint16_t opcode);
void chip8_execute(Chip8 *chip8, DecodedOpcode decoded);