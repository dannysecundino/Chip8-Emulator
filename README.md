# CHIP-8 Emulator

A CHIP-8 emulator written in C, using SDL2 for graphics, keyboard input, and audio. It loads CHIP-8 ROMs, interprets their instructions, and reproduces the virtual machine's display, keypad, and sound behavior.

## About the Project

This project was developed after the **Microprocessors** course at the **Federal University of Ceará (UFC)**.

The idea, however, came one semester earlier, during a vacation. I decided to wait until I had completed the course before starting the implementation. I wanted to understand what happens inside the CHIP-8 machine and what the emulator was actually recreating, rather than simply writing the code without understanding the underlying concepts.

The project is currently a working MVP that can be compiled and launched from the terminal. It provides the core emulation logic together with an SDL2 window, keyboard controls, and basic audio output. The implementation is still open to improvements and further compatibility testing.

## Features

- CHIP-8 memory, registers, stack, program counter, and timers.
- Fetch-decode-execute instruction cycle.
- CHIP-8 ROM loading.
- 64 × 32 monochrome display, rendered through SDL2.
- 16-key CHIP-8 keypad mapped to the computer keyboard.
- Delay and sound timer updates.
- Basic square-wave audio output through SDL2.

## Technology Stack

- **C** — implements the virtual machine and coordinates the emulator.
- **GCC** — compiles and links the source files.
- **SDL2** — provides the window, rendering, keyboard-event handling, and audio device interface.
- **C standard library** — provides utilities for memory operations, file handling, fixed-width integer types, and pseudo-random number generation.
- **`sdl2-config`** — supplies the SDL2 compiler and linker flags during the build.

## Project Structure

```text
.
├── chip8                 # Compiled executable (generated during build)
├── code/
│   ├── audio.c
│   ├── audio.h
│   ├── chip8.c
│   ├── chip8.h
│   ├── gui.c
│   ├── gui.h
│   └── main.c
├── games/                # CHIP-8 ROM files (.ch8)
└── README.md
```

### Source Files

| File | Responsibility |
|---|---|
| `main.c` | Application entry point. Reads the ROM path from the command line, initializes the CHIP-8 machine and SDL2 modules, and runs the main loop. The loop processes input, executes instructions, updates audio and timers, renders the display, and keeps the frame rate near its target. |
| `chip8.h` | Defines the CHIP-8 constants, machine state (`Chip8`), decoded instruction structure (`DecodedOpcode`), and public function declarations. |
| `chip8.c` | Implements the CHIP-8 core: machine initialization, ROM loading, instruction fetching and decoding, opcode execution, the fetch-decode-execute cycle, and timer updates. |
| `gui.h` | Defines the GUI structure, display dimensions, and functions exposed by the graphics and input module. |
| `gui.c` | Implements the SDL2 window and renderer, converts the CHIP-8 display buffer into pixels, draws the screen, handles window events, and maps physical keyboard keys to the CHIP-8 keypad. |
| `audio.h` | Defines the audio state and declares the audio initialization, beep-control, and cleanup functions. |
| `audio.c` | Implements SDL2 audio initialization and cleanup. Its audio callback generates a square-wave tone and smoothly adjusts its volume; the sound timer controls whether the tone is active. |

The `games/` directory stores ROM files. Any compatible ROM can be added there; the emulator does not depend on a fixed list of games.

## Requirements

You need:

- GCC
- SDL2 development libraries
- The `sdl2-config` utility

On Debian-based Linux distributions, the compiler and SDL2 development package are commonly available through `build-essential` and `libsdl2-dev`.

## Compilation

Run the following commands from the project root:

```bash
cd code
gcc -Wall -Wextra main.c chip8.c gui.c audio.c -o ../chip8 $(sdl2-config --cflags --libs)
cd ..
```

This compiles the four C source files and creates the `chip8` executable in the project root.

## Running

From the project root, pass the path to a CHIP-8 ROM as the first argument:

```bash
./chip8 games/<rom-file>.ch8
```

Replace `<rom-file>.ch8` with the name and path of the ROM you want to run. For example, the path must point to an existing `.ch8` file inside `games/`.

Press **Esc** or close the emulator window to exit.

### Keyboard Mapping

The computer keyboard is mapped to the CHIP-8 keypad as follows:

```text
Computer keyboard    CHIP-8 keypad

1  2  3  4           1  2  3  C
Q  W  E  R           4  5  6  D
A  S  D  F           7  8  9  E
Z  X  C  V           A  0  B  F
```

The mapping uses physical key scancodes, so the control layout remains consistent across different keyboard layouts.

## Notes

- The emulator targets approximately **60 frames per second** and executes a configurable batch of instructions per frame (`CYCLES_PER_FRAME` in `main.c`). The current setting is 10 instructions per frame.
- The delay and sound timers are updated once per frame.
- Audio initialization is non-fatal. If SDL2 cannot open an audio device, the emulator continues running without sound and prints a warning.
