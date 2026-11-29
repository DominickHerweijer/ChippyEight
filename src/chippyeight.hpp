#pragma once

#include <cstdint>
#include <string>
#include <array>

class ChippyEight {
private:
    std::array<uint8_t, 4096> memory{};
    std::array<uint8_t, 16> registers{};

    uint16_t pc{0x200};
    uint16_t index{};

public:
    ChippyEight(const std::string& romPath);
    /**
     * Fetch the opcode and advance the PC
     *
     * @returns the current opcode under the PC
     */
    uint16_t fetchOpcode();

};

bool hiiii();