#pragma once

#include <cstdint>
#include <string>
#include <array>
#include <stack>
#include <sys/types.h>

const int SCREEN_WIDTH = 64;
const int SCREEN_HEIGHT = 32;

class ChippyEight {
private:
    // Does it make sense to put this here? given we copy it into the array we essentially have it double?
    // Ig it doesn't matter too much if it works
    static constexpr const std::array<uint8_t, 80> fontdata {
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
    std::array<uint8_t, 4096> memory{};
    std::array<uint8_t, 16> registers{};
    uint8_t timerSound = 0;
    uint8_t timerDelay = 0;

    uint16_t pc{0x200};
    uint16_t index = 0;
    std::stack<uint16_t> subroutines{};
 
    // 64 x 32 screen size divided by 8 as each uint is 8 bits which in our case is equal to 8 pixels that could be on or off
    // Alternatively it could be an array of bool without the div 8?
    std::array<uint8_t, SCREEN_HEIGHT * SCREEN_WIDTH / 8> backBuffer{};
public:
    ChippyEight(const std::string& romPath);
    /**
     * Fetch the opcode and advance the PC
     *
     * @returns the current opcode under the PC
     */
    uint16_t fetchOpcode();

    /**
     * Clears the backbuffer (idk if I should even annotate these functions prob not rly)
     */
    void clearScreen();

    // should I make the const std::array<uint8_t, SCREEN_HEIGHT * SCREEN_WIDTH / 8>& a type? who knows not me, I do know I probavbly should but also it works like this so urgh
    const std::array<uint8_t, SCREEN_HEIGHT * SCREEN_WIDTH / 8>& getBackBuffer() const;

    void setProgramCounter(uint16_t pc);
    void setVariableRegister(uint8_t vr, uint8_t value);
    void addValueToVariableRegister(uint8_t vr, uint8_t value);
    void setIndex(uint16_t value);
    void drawSprite(uint8_t vrx, uint8_t vry, uint8_t value);
};

