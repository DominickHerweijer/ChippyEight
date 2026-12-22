#include "chippyeight.hpp"
#include <SDL3/SDL_timer.h>
#include <chrono>
#include <cstdint>
#include <format>
#include <fstream>
#include <iostream>
#include <random>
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

    // Copy the fontdata into the start of the memory array, used to be 0x50 but 0x0 is easier bcs then FX29 doesn't need an offset
    std::copy(std::begin(fontdata), std::end(fontdata), std::begin(memory));
}

uint16_t ChippyEight::fetchOpcode() {
    // Shift the first byte into the high half of the uint16, then OR the second byte into the low half
    // e.g. 0xA2, 0x2A -> 0xA200 -> 0xA22A
    uint16_t opcode = static_cast<uint16_t>((memory[pc] << 8 | memory[pc + 1]));
    pc += 2;
    return opcode;
}

const uint8_t& ChippyEight::getSoundTimer() {
    return soundTimer;
}

void ChippyEight::decrementTimers() {
    if (delayTimer > 0) { delayTimer--; }
    if (soundTimer > 0) { soundTimer--; }
}

void ChippyEight::keyUp(uint8_t keyIndex) {
    keypad[keyIndex] = 0;
}

void ChippyEight::keyDown(uint8_t keyIndex) {
    keypad[keyIndex] = 1;
}

std::array<uint8_t, SCREEN_HEIGHT * SCREEN_WIDTH / 8> const & ChippyEight::getBackBuffer() const {
    return backBuffer;
}

void ChippyEight::clearScreen() {
    // each u8 is 8 pixels; set to 00000000 meaning all pixels off
    backBuffer.fill(0x00);
}

void ChippyEight::returnSubroutine() {
    // Pop the pc to return to from the stack and set the PC to that addr
    uint16_t pc = callstack.top();
    callstack.pop();
    setProgramCounter(pc);
};

void ChippyEight::setProgramCounter(uint16_t pc) {
    this->pc = pc;
}

void ChippyEight::callSubroutine(uint16_t pc) {
    // Push the current PC to the stack and then set the the PC to NNN 
    callstack.push(this->pc);
    setProgramCounter(pc);
}

void ChippyEight::conditionalSkipValue(CompareType ct, uint8_t vr, uint8_t value) {
    switch (ct) {
        case CompareType::EQUAL:
            if (registers[vr] == value) {
                pc += 2;
            }
        return;

        case CompareType::NOTEQUAL:
            if (registers[vr] != value) {
                pc += 2;
            }
        return;
    }
    throw std::runtime_error("Insane that you managed to hit this?");
}

void ChippyEight::conditionalSkipRegister(CompareType ct, uint8_t vrx, uint8_t vry) {
    switch (ct) {
        case CompareType::EQUAL:
            if (registers[vrx] == registers[vry]) {
                pc += 2;
            }
        return;

        case CompareType::NOTEQUAL:
            if (registers[vrx] != registers[vry]) {
                pc += 2;
            }
        return;
    }
    throw std::runtime_error("Insane that you managed to hit this?");
};

void ChippyEight::setVariableRegister(uint8_t vr, uint8_t value) {
    registers[vr] = value;
}

void ChippyEight::addValueToVariableRegister(uint8_t vr, uint8_t value) {
    registers[vr] += value;
}

void ChippyEight::operateOnRegister(uint8_t operationByte, uint8_t vrx, uint8_t vry) {
    switch (operationByte) {
        
        case 0x0:
            registers[vrx] = registers[vry];
        break;

        // 0x1, 0x2, 0x3 seem to need setting of vF to 0 bcs of a quirk in the cosmac VIP
        case 0x1:
            registers[vrx] |= registers[vry];
            registers[0xF] = 0;
        break;

        case 0x2: 
            registers[vrx] &= registers[vry];
            registers[0xF] = 0;
        break;

        case 0x3:
            registers[vrx] ^= registers[vry];
            registers[0xF] = 0;
        break;

        // Supposedly I have to add {} here to make the scope clear to the compiler? case blocks are not scoped? I don't rly understand
        case 0x4: {
            uint16_t sum = registers[vrx] + registers[vry];
            registers[vrx] = sum;
            registers[0xF] = (sum > 0xFF) ? 1 : 0;
        }
        break;

        case 0x5: {
            // borrow if vx is larger or equal to vy then subtract vy from vx store it in vx and set the flag
            uint8_t flag = registers[vrx] >= registers[vry];
            registers[vrx] -= registers[vry];
            registers[0xF] = flag;
        }
        break;

        case 0x6: {
            // Take the least significant bit store it as a flag and shift vy right by 1 and store it in vrx setting the flag on vf
            // using vy instead of vx is a cosmac vip quirk, later interpreters shift vx in place
            uint8_t flag = registers[vry] & 0x1;
            registers[vrx] = registers[vry] >> 1;
            registers[0xF] = flag;
        } 
        break;

        case 0x7: {
            // borrow if vy is larger or equal to vx then subtract vx from vy store it in vx and set the flag
            uint8_t flag = registers[vry] >= registers[vrx];
            registers[vrx] = registers[vry] - registers[vrx];
            registers[0xF] = flag;
        }
        break;

        case 0xE: {
            // Take the most significant bit store it as a flag and shift vy left by 1 and store it in vrx setting the flag on vf
            // same cosmac vip quirk as 0x6 where we use vy
            uint8_t flag = (registers[vry] >> 7) & 0x1;
            registers[vrx] = registers[vry] << 1;
            registers[0xF] = flag;
        }
        break;

        default:
            throw std::runtime_error("Insane that you managed to hit this? 8");
        break;
        
    }
}

void ChippyEight::setIndex(uint16_t value) {
    index = value;
}

void ChippyEight::setProgramCounterWithOffset(uint16_t pc) {
    this->pc = pc + registers[0x0];
}

void ChippyEight::setVariableRegisterRandomByte(uint8_t vr, uint16_t nn) {
    // Pseudo random number as we don't need ultimate randomness
    unsigned int seed = std::chrono::system_clock::now().time_since_epoch().count();
    std::minstd_rand gen(seed);

    // Define the inclusive range [0, 255]
    std::uniform_int_distribution<int> dist(0, 255);
    uint8_t rd_byte = dist(gen);

    registers[vr] = rd_byte & nn;
}

void ChippyEight::drawSprite(uint8_t vrx, uint8_t vry, uint8_t value) { 
    // Reset the VF flag
    registers[0xF] = 0;
    uint8_t shouldSetFlag = 0;
    
    // + 7 to deal with throwing away of the remainder otherwise only any multiple of 8 would find the right number
    int bytesPerRow  = (SCREEN_WIDTH + 7) / 8;
    int ypos = registers[vry] % SCREEN_HEIGHT;
    int xpos = registers[vrx] % SCREEN_WIDTH;
    // multiply by the amount of bytes in the row to go to the correct y position
    // eg: lets say we are at y=1 there and there are 8 bytes which means index 7 is the last index of the first row
    // then doing 1 * 8 gives us the 1st index of the 2nd row  
    int rowOffset = ypos * bytesPerRow;
    // divide by the number of bits in a byte quite simple if our x is 16 we get 2 which is the highest bit in the 3rd byte of that row
    int byteInRow = xpos / 8;
    // combine offset and the byte in that row to get the correct index
    int byteIndex = rowOffset + byteInRow;
    int bitOffset = xpos % 8;
    
    for (uint16_t i = index; i < index + value; i++) {
        // Get the bitmask from the index addr we probably still have to check this is not OOB?
        uint8_t bitMask = memory[i];
        // shift the bitmask in the index addr right by the offset of the bit index inside of the byte ie: if we are at bit 6 in the byte we >> 6 to only xor the last 2 bits 
        // 1111 0011 we get 0000 0011 and then on the next byte we shift left by 8 - offset this getting us 2 in this case thus 1100 1100 getting us this mask
        // eg:     
        // 0000 0000 0000 0000
        // 0000 0011 1100 1100 and as it shows it put the bitmask starting from the 6th bit of the first byte until the 6th bit of the 2nd byte (5 if 0 indexed ig)
        shouldSetFlag                   |= backBuffer[byteIndex] & (bitMask >> bitOffset);
        backBuffer[byteIndex]           ^= bitMask >> bitOffset;
        if (byteIndex + 1 < rowOffset + bytesPerRow) {
            shouldSetFlag               |= backBuffer[byteIndex + 1] & (bitMask << (8 - bitOffset));
            backBuffer[(byteIndex + 1)] ^= bitMask << (8 - bitOffset);
        }
        
        // Increment the byteIndex and rowOffset bcs rowOffset is used to check if we go OOB in the shift left action
        byteIndex += bytesPerRow;
        rowOffset += bytesPerRow;
        if (byteIndex >= backBuffer.size()) { break; }
    }

    if (shouldSetFlag) { registers[0xF] = 1; }
    DxyN_Flag = true;
}

void ChippyEight::conditionalSkipOnKeyState(uint8_t operationByte, uint8_t vr) {
    // Check if the key with index in Vx is pressed down or not; we have to bitwise and to guarantee no OOB
    const bool keyState = keypad[(registers[vr] & 0x0F)];
    switch(operationByte) {
        case 0x9E:
            // Skip the next instruction if the key in vx is pressed
            if (!keyState) { return; }
            setProgramCounter(this->pc + 2);
        break;

        case 0xA1:
            // Skip the next instruction if the key in vx is not pressed
            if (keyState) { return; }
            setProgramCounter(this->pc + 2);
        break;
    }
}

void ChippyEight::miscOperations(uint8_t operationByte, uint8_t vr) {
    switch(operationByte) {
        case 0x07: 
            registers[vr] = delayTimer;
        break;

        case 0x0A: 
            // Store the addr of vx so the event loop in main can put the key in it, as long as this is not a nullptr we are waiting for a key
            Fx0A_Pointer = &registers[vr];
        break;

        case 0x15:
            delayTimer = registers[vr];
        break;

        case 0x18:
            soundTimer = registers[vr];
        break;

        case 0x1E:
            index += registers[vr];
        break;

        case 0x29:
            // each font char is 5 bytes and the font starts at 0x0 so the char times 5 is the addr of that char
            index = (registers[vr] & 0x0F) * 5;
        break;

        case 0x33:
            // BCD, store the hundreds tens and ones of vx in index, index + 1 and index + 2
            memory[index]     =  registers[vr] / 100;
            memory[index + 1] = (registers[vr] / 10) % 10;
            memory[index + 2] =  registers[vr] % 10; 
        break;

        case 0x55: {
            // incrementing index here is a cosmac vip quirk, modern interpreters leave index alone
            int i = 0;
            while  (i <= vr) {
                memory[index] = registers[i];

                index++;
                i++;
            }
        }
        break;

        case 0x65: {
            // same quirk as FX55 where index gets incremented
            int i = 0;
            while  (i <= vr) {
                registers[i] = memory[index];

                index++;
                i++;
            }
        }
        break;
    }
}

void ChippyEight::debugLog(uint16_t opcode) {
    std::cout << std::format("OP code: {:X} | Stack size: {}", opcode, callstack.size()) << std::endl;
};