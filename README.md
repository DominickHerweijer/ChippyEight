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
- `8XY0` - `8XYE` all the register ops, with the COSMAC VIP quirks (VF reset on `8XY1`/`8XY2`/`8XY3`, shifts use VY)
- `9XY0` skip if VX != VY
- `ANNN` set the index register
- `BNNN` jump with offset V0
- `CXNN` random byte & NN
- `DXYN` draw, ~~sort of... still working on the XOR part (DXYN is hard)~~ NAH IT WORKS WOOOOOOOOOO
- `FX07`, `FX15`, `FX18` get/set the delay and sound timer
- `FX1E` add VX to the index
- `FX29` point the index at the font char in VX
- `FX33` BCD of VX into memory
- `FX55` / `FX65` store/load registers, with the COSMAC VIP quirk of incrementing the index

Still to do:

- `FX0A` wait for key, going to do a pseudo interrupt instead of looping in the opcode
- `EX9E` / `EXA1` skip if key is (not) pressed
- input, mapping the COSMAC keypad onto the left side of the keyboard (1234 / QWER / ASDF / ZXCV)
- timers and sound probably?

Progress images 2026-12-21:
![3-corax chip-8 test results](images/CHIP_8_TEST_CORAX_RESULTS.png.png)
![IBM logo](images/CHIP_8_TEST_FLAGS_RESULT.png)