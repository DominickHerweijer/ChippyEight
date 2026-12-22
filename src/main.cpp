#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_dialog.h>
#include <SDL3/SDL_messagebox.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_render.h>
#include <iostream>
#include <string>

#include "chippyeight.hpp"

const int SCALE = 10;

constexpr int SAMPLE_RATE = 8000;

struct App {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* texture = nullptr;
    SDL_AudioStream* stream = nullptr;
    // The pitch of the beep in Hz
    float soundFrequency = 160.0f;
    // How far we are into the current wave from 0 to 1, we keep this between frames otherwise you hear clicks
    float audioPhase = 0.0f;

    bool done = false;
};

bool start(App& app) {
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
    app.window = SDL_CreateWindow("Chippy Eight", SCREEN_WIDTH * SCALE, SCREEN_HEIGHT * SCALE, SDL_WINDOW_VULKAN );
    if (app.window == nullptr) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create window: %s\n", SDL_GetError());
        return false;
    }

    app.renderer = SDL_CreateRenderer(app.window, nullptr);
    if (app.renderer == nullptr) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create renderer: %s\n", SDL_GetError());
        return false;
    }
    
    if (!SDL_SetRenderVSync(app.renderer, 1)) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not enable VSync: %s\n", SDL_GetError());
        return false;
    };
    
    app.texture = SDL_CreateTexture(app.renderer, SDL_PIXELFORMAT_INDEX8, SDL_TEXTUREACCESS_STREAMING, SCREEN_WIDTH, SCREEN_HEIGHT);
    if (app.texture == nullptr) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create SDL streaming texture: %s\n", SDL_GetError());
        return false;
    }

    if (!SDL_SetTextureScaleMode(app.texture, SDL_SCALEMODE_NEAREST)) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not set scale mode on texture: %s\n", SDL_GetError());
        return false;
    }

    SDL_Palette* palette = SDL_CreatePalette(2);
    if (!palette) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create SDL palette: %s\n", SDL_GetError());
        return false;
    }

    SDL_Color colors[2] = {
        SDL_Color {
            15,
            15,
            15,
            255
        },
        SDL_Color {
            255,
            255,
            255,
            255
        }
    };
    if (!SDL_SetPaletteColors(palette, colors, 0, 2)) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not set colors in SDL palette: %s\n", SDL_GetError());
        return false;   
    }

    // why?
    if (!SDL_SetTexturePalette(app.texture, palette)) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not set palette for SDL texture: %s\n", SDL_GetError());
        return false;   
    }

    // Mono, 32 bit float samples at 8000 samples per second, more than enough for a beep
    SDL_AudioSpec spec;
    spec.channels = 1;
    spec.format = SDL_AUDIO_F32;
    spec.freq = SAMPLE_RATE;
    app.stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (!app.stream) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Couldn't create audio stream: %s", SDL_GetError());
        return false;
    }

    // SDL opens the device paused so we have to resume it before it can play anything
    if (!SDL_ResumeAudioStreamDevice(app.stream)) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Couldn't resume audio stream: %s", SDL_GetError());
        return false;
    }

    return true;
}

void update(App& app, ChippyEight& chippyeight){
    auto opcode = chippyeight.fetchOpcode();
    switch (opcode >> 12) {
        case 0x0:
            if (opcode == 0x00E0) { chippyeight.clearScreen(); } 
            // Pop the addr from the stack and set to PC to it
            if (opcode == 0x00EE) { chippyeight.returnSubroutine(); }
        break;

        case 0x1:
            // bitwise and with 00001111 11111111 to keep NNN from the 1NNN instruction
            chippyeight.setProgramCounter(opcode & 0x0FFF);
        break;

        case 0x2: 
            // push the incremented PC from fetchopcode onto stack and then set the PC to the addr in NNN
            chippyeight.callSubroutine(opcode & 0x0FFF);
        break;

        case 0x3: 
            // Skip the next instruction if vx is equal to NN
            chippyeight.conditionalSkipValue(CompareType::EQUAL, (opcode & 0x0F00) >> 8, opcode & 0x00FF);
        break;

        case 0x4: 
            // Skip the next instruction if vx is not equal NN
            chippyeight.conditionalSkipValue(CompareType::NOTEQUAL, (opcode & 0x0F00) >> 8, opcode & 0x00FF);
        break;

        case 0x5:
            // Skip the next instruction if vx is equal to vy
            chippyeight.conditionalSkipRegister(CompareType::EQUAL, (opcode & 0x0F00) >> 8, (opcode & 0x00F0) >> 4);
        break;

        case 0x6:
            // bitwise and opcode with 0F00 to keep the 2nd nibble of the high byte and shift right to then get its value; 
            // bitwise and opcode with 00FF to keep the value to put into the register
            chippyeight.setVariableRegister((opcode & 0x0F00) >> 8, opcode & 0x00FF);
        break;

        case 0x7:
            // bitwise and opcode with 0F00 to keep the 2nd nibble of the high byte and shift right to then get its value; 
            // bitwise and opcode with 00FF to keep the value to put into the register
            chippyeight.addValueToVariableRegister((opcode & 0x0F00) >> 8, opcode & 0x00FF);
        break;

        case 0x8:
            // Pass the least significant nibble to the function to be able to infer the operation we have to do and the respective addresses to the function
            chippyeight.operateOnRegister(opcode & 0x000F, (opcode & 0x0F00) >> 8, (opcode & 0x00F0) >> 4);
        break;

        case 0x9:
            // Skip the next instruction if vx is not equal to vy
            chippyeight.conditionalSkipRegister(CompareType::NOTEQUAL, (opcode & 0x0F00) >> 8, (opcode & 0x00F0) >> 4);
        break;

        case 0xA:
            // bitwise and with 00001111 11111111 to keep NNN from the ANNN instruction
            chippyeight.setIndex(opcode & 0x0FFF);
        break;

        case 0xB:
            chippyeight.setProgramCounterWithOffset(opcode & 0x0FFF);
        break;

        case 0xC:
            // Get the register to store the random byte in and the byte to bitwise and with
            chippyeight.setVariableRegisterRandomByte((opcode & 0xF00) >> 8, opcode & 0x00FF);
        break;

        case 0xD:
            // get the low nybble of the high byte and shift right by 8 X 
            // get the high nybble of the low byte and shift right by 4
            // get the low nybble of the low byte 
            chippyeight.drawSprite((opcode & 0x0F00) >> 8, (opcode & 0x00F0) >> 4, opcode & 0x000F);
        break;

        case 0xE:
            // Get the low byte of the opcode as that tells us if we skip on pressed (9E) or not pressed (A1)
            // Get the low nybble of the high byte which tells us the register that holds the key
            chippyeight.conditionalSkipOnKeyState(opcode & 0x00FF, (opcode & 0x0F00) >> 8);
        break;

        case 0xF:
            // Get the low byte of the opcode as that tells us which instruction to execute
            // Get the low nybble of the high byte which tells us the register we need
            chippyeight.miscOperations(opcode & 0x00FF, (opcode & 0x0F00) >> 8);
        break;

        default:
            // Need to find a neater way to log things but its ok for now
            chippyeight.debugLog(opcode);
        break;
    }
}

void render(App& app, const ChippyEight& chippyeight) {
    SDL_RenderClear(app.renderer);
    
    void* dstPixels; 
    int dstPitch;
    if (SDL_LockTexture(app.texture, nullptr, &dstPixels, &dstPitch)) {
        bool res = SDL_ConvertPixels(
            SCREEN_WIDTH, SCREEN_HEIGHT,
            SDL_PIXELFORMAT_INDEX1MSB, chippyeight.getBackBuffer().data(), (SCREEN_WIDTH + 7) / 8, // Source 1-bit array
            SDL_PIXELFORMAT_INDEX8,  dstPixels,  dstPitch         // Destination GPU texture
        );
        if (!res) {
            SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not convert pixels for backbuffer: %s\n", SDL_GetError());
            return;
        }
        SDL_UnlockTexture(app.texture);
    }

    SDL_RenderTexture(app.renderer, app.texture, nullptr, nullptr);
    SDL_RenderPresent(app.renderer);
}

void playSound(App& app) {
    // Keep 3 frames of audio queued so it doesn't run dry when a frame takes a bit longer
    constexpr int maxSamples = SAMPLE_RATE / 60 * 3;
    constexpr float volume = 0.1f;

    // SDL gives us the queued amount in bytes so divide by the size of a sample, then only fill up what is missing
    const int queued = SDL_GetAudioStreamQueued(app.stream) / static_cast<int>(sizeof(float));
    const int needed = maxSamples - queued;
    if (needed <= 0) { return; }

    // How much of the wave we move forward per sample
    const float step = app.soundFrequency / SAMPLE_RATE;
    float samples[maxSamples];
    for (int i = 0; i < needed; i++) {
        // Square wave, first half of the wave is high and the second half is low
        samples[i] = app.audioPhase < 0.5f ? volume : -volume;
        app.audioPhase += step;
        if (app.audioPhase >= 1.0f) { app.audioPhase -= 1.0f; }
    }

    if (!SDL_PutAudioStreamData(app.stream, samples, needed * static_cast<int>(sizeof(float)))) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Couldn't put data in audio stream: %s", SDL_GetError());
    }
}

// The index in the array is the chip 8 key and the value is the key on our keyboard, thats why the order looks weird
// 1 2 3 C    1 2 3 4
// 4 5 6 D -> Q W E R
// 7 8 9 E    A S D F
// A 0 B F    Z X C V
constexpr SDL_Scancode keymap[16] = {
     SDL_SCANCODE_X,
     SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3,
     SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E,
     SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_D,
    SDL_SCANCODE_Z,SDL_SCANCODE_C,
    SDL_SCANCODE_4,SDL_SCANCODE_R,SDL_SCANCODE_F,
    SDL_SCANCODE_V
};

// Find which chip 8 key belongs to the scancode, -1 means the key is not mapped to anything
int scanCodeToChip8(SDL_Scancode sc) {
    for (int i = 0; i < 16; i++) {
        if (keymap[i] == sc) {
            return i;
        }
    }
    return -1;
}

int main(int argc, char *argv[]) {
    App app;
    if (!start(app)) { return 1; }

    if (argc < 2) { 
        std::cerr << "Must supply the rom as the first argument ie: program [path]" << std::endl;
        return 1; 
    }
    std::string path = argv[1];
    ChippyEight chippyeight(path);
    
    Uint64 lastTime = SDL_GetTicks(), currentTime;
    const double actionsPerSecond = 60.0;
    const double actionInterval = 1.0 / actionsPerSecond;
    double timeAccumulator = 0.0;
    while (!app.done) {
        currentTime = SDL_GetTicks();
        double deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;
        if (deltaTime > 0.25) {
            deltaTime = 0.25;
        }
        timeAccumulator += deltaTime;
        
        while (timeAccumulator >= actionInterval) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_EVENT_QUIT) {
                    app.done = true;
                }

                if (event.type == SDL_EVENT_KEY_DOWN) {
                    int key = scanCodeToChip8(event.key.scancode);
                    if (key == -1) { continue; }

                    chippyeight.keyDown(key);
                }

                if (event.type == SDL_EVENT_KEY_UP) {
                    int key = scanCodeToChip8(event.key.scancode);
                    if (key == -1) { continue; }

                    chippyeight.keyUp(key);
                    
                    // If Fx0A is waiting for a key put it in the register and reset the pointer so we continue executing
                    // this is on key up and not key down bcs the cosmac vip waits for the key to be released
                    if (chippyeight.Fx0A_Pointer == nullptr) { continue; }
                    *chippyeight.Fx0A_Pointer = key;
                    chippyeight.Fx0A_Pointer  = nullptr;
                }
            }

            chippyeight.decrementTimers();
            if (chippyeight.getSoundTimer()) {
                playSound(app);
            }

            for (int i = 0; i < 11; i++) {
                // Fx0A is still waiting for a key so dont execute any instructions, the timers and rendering do keep going
                if (chippyeight.Fx0A_Pointer != nullptr) { break; }
                update(app, chippyeight);

                // We drew a sprite so wait for the next frame, reset the flag otherwse we would stop after every instruction
                if (chippyeight.DxyN_Flag) {
                    chippyeight.DxyN_Flag = false;
                    break;
                }
            }
        
            render(app, chippyeight);    
            timeAccumulator -= actionInterval;
        }
    }

    // we need to destroy the palette too? do we need to store this in the app? idk
    SDL_DestroyAudioStream(app.stream);
    SDL_DestroyTexture(app.texture);
    SDL_DestroyRenderer(app.renderer);
    SDL_DestroyWindow(app.window);

    SDL_Quit();
    return 0;
}

