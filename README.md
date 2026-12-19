# ChippyEight

ChippyEight is a CHIP-8 emulator (technically an interpreter but semantics) following CHIP-8 as per the COSMAC VIP

Mostly a learning project, so expect some questionable decisions and comments asking myself why I did things

## Building

You need CMake (3.20+), Ninja, clang and SDL3 installed

```sh
cmake --preset clang
cmake --build --preset clang
```

## Running

Pass the path to a rom as the first argument, there are a few in `roms/` to try out

```sh
./build/chippy_eight "roms/IBM Logo.ch8"
```

## Progress

Opcodes that work so far:

- `00E0` clear the screen
- `00EE` return from subroutine
- `1NNN` jump
- `2NNN` call subroutine
- `3XNN` skip if VX == NN
- `4XNN` skip if VX != NN
- `5XY0` skip if VX == VY
- `6XNN` set register VX
- `7XNN` add to register VX
- `9XY0` skip if VX != VY
- `ANNN` set the index register
- `DXYN` draw, ~~sort of... still working on the XOR part (DXYN is hard)~~ NAH IT WORKS WOOOOOOOOOO

Still to do:

- the rest of the opcodes
- input, mapping the COSMAC keypad onto the left side of the keyboard (1234 / QWER / ASDF / ZXCV)
- timers and sound probably?

Progress images 2026-12-19:
![IBM logo](images/IBM_LOGO.png)
![3-corax chip-8 test results](images/CHIP_8_TEST_RESULTS.png)