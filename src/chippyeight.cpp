#include "chippyeight.hpp"
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <stdexcept>

ChippyEight::ChippyEight(const std::string& romPath) {
    // Open the file in binary mode, and seek to the end
    std::ifstream file(romPath, std::ios::binary | std::ios::ate);
    if (!file) {
        throw std::runtime_error("Failed to open ROM: " + romPath);
    }

    // read the current position of the filestream (thats the right term I think?) then check if it will fit in the writable slot of memory given that 0x000 to 0x200 is reserved for the system
    const auto size = file.tellg();
    if (size < 0 || size > 4096 - 0x200) {
        throw std::runtime_error("Invalid ROM size");
    }

    file.seekg(0, std::ios::beg);

    // get a pointer to the array data as a char* given file.read needs that type. we offset by 0x200 again as that is where in memory we want to start writing
    char* destination = reinterpret_cast<char*>(memory.data() + 0x200);
    file.read(destination, size);
    if (!file) {
        throw std::runtime_error("Failed to read ROM");
    }

    // Copy the fontdata into the memory array at index 0x50? Expirement SUCCESS WOOO
    std::copy(std::begin(fontdata), std::end(fontdata), std::begin(memory) + 0x50);
}

uint16_t ChippyEight::fetchOpcode() {
    // Shift the first byte into the high half of the uint16, then OR the second byte into the low half
    // e.g. 0xA2, 0x2A -> 0xA200 -> 0xA22A
    uint16_t opcode = static_cast<uint16_t>((memory[pc] << 8 | memory[pc + 1]));
    pc += 2;
    return opcode;
}

void ChippyEight::clearScreen() {
    // each u8 is 8 pixels; set to 00000000 meaning all pixels off
    backBuffer.fill(0x00);
}

std::array<uint8_t, SCREEN_HEIGHT * SCREEN_WIDTH / 8> const & ChippyEight::getBackBuffer() const {
    return backBuffer;
}

void ChippyEight::setProgramCounter(uint16_t pc) {
    this->pc = pc;
}

void ChippyEight::setVariableRegister(uint8_t vr, uint8_t value) {
    registers[vr] = value;
}

void ChippyEight::addValueToVariableRegister(uint8_t vr, uint8_t value) {
    registers[vr] += value;
}

void ChippyEight::setIndex(uint16_t value) {
    index = value;
}

void ChippyEight::drawSprite(uint8_t vrx, uint8_t vry, uint8_t value) { 
    // 0xFF 0xAF we can index into a bit inside a byte have to figure out how to do that
    // we have to XOR by the values stored in memory and we take value bytes DXYN the N nybble out of memory starting at index
    // then we XOR bytes starting at vrx vry for value rows 
    for (uint16_t i = index; i <= index + value; i++) {
        backBuffer[registers[vrx] + registers[vry]] 
    }
}