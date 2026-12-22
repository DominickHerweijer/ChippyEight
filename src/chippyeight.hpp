#pragma once

#include <bitset>
#include <cstdint>
#include <string>
#include <array>
#include <stack>
#include <sys/types.h>

constexpr int SCREEN_WIDTH = 64;
constexpr int SCREEN_HEIGHT = 32;
enum CompareType {
    EQUAL,
    NOTEQUAL
};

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
    // Idk if this is rly want I want to end up doing? maybe bitset or array bool is better
    std::bitset<16> keypad{};
    uint8_t soundTimer = 0;
    uint8_t delayTimer = 0;

    uint16_t pc{0x200};
    uint16_t index = 0;
    // idk what to name this
    std::stack<uint16_t> callstack{};
 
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

    const uint8_t& getSoundTimer();
    void decrementTimers();

    void keyUp(uint8_t keyIndex);
    void keyDown(uint8_t keyIndex);

    // should I make the const std::array<uint8_t, SCREEN_HEIGHT * SCREEN_WIDTH / 8>& a type? who knows not me, I do know I probavbly should but also it works like this so urgh
    const std::array<uint8_t, SCREEN_HEIGHT * SCREEN_WIDTH / 8>& getBackBuffer() const;

    // should name these functions better to match the naming in the specification
    // 00E0
    void clearScreen();
    // 00EE
    void returnSubroutine();
    // 1NNN
    void setProgramCounter(uint16_t pc);
    // 2NNN
    void callSubroutine(uint16_t pc);
    // 3xNN && 4xNN || the names of skipvalue and skipregister suck bcs we are skipping the next instruction not a value or register we compare to a value or register
    void conditionalSkipValue(CompareType ct, uint8_t vr, uint8_t value);
    // 5xNN && 9xNN
    void conditionalSkipRegister(CompareType ct, uint8_t vrx, uint8_t vry);
    // 6xNN
    void setVariableRegister(uint8_t vr, uint8_t value);
    // 7xNN
    void addValueToVariableRegister(uint8_t vr, uint8_t value);
    // 8xy0 8xy1 8xy2 8xy3 8xy4 8xy5 8xy6 8xy7 8xyE 
    void operateOnRegister(uint8_t operationByte, uint8_t vrx, uint8_t vry);
    // ANNN
    void setIndex(uint16_t value);
    // BNNN
    void setProgramCounterWithOffset(uint16_t pc);
    // CxNN 
    void setVariableRegisterRandomByte(uint8_t vr, uint16_t nn);
    // DXYN
    void drawSprite(uint8_t vrx, uint8_t vry, uint8_t value);
    // Ex9E ExA1
    void conditionalSkipOnKeyState(uint8_t operationByte, uint8_t vr);
    // Fx**
    void miscOperations(uint8_t operationByte, uint8_t vr);
    // Points to the register Fx0A wants the key in, nullptr means we are not waiting for a key
    uint8_t* Fx0A_Pointer = nullptr;
    // Gets set when DxyN draws a sprite so main knows to stop for this frame, the cosmac vip can only draw 1 sprite per frame
    bool DxyN_Flag = false;
    
    
    void debugLog(uint16_t opcode);
};

