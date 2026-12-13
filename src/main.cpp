#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_dialog.h>
#include <SDL3/SDL_messagebox.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_render.h>
#include <cstdlib>
#include <iostream>
#include <string>

#include "chippyeight.hpp"

struct FileDialogResult {
    bool selectedFile;
    std::string file;
};

void showFileDialog(SDL_Window* window, FileDialogResult* result) {
    const SDL_DialogFileFilter filters[] = {
        { "chip-8 rom",  "ch8" }
    };

    SDL_ShowOpenFileDialog(
    [](void* userdata, const char* const* fileslist, int filter) {
        FileDialogResult* result = static_cast<FileDialogResult*>(userdata);

        if (fileslist == nullptr) {  
            SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Dialog error: %s", SDL_GetError());
            exit(1);
        }

        // User cancelled out of file dialog
        if (fileslist[0] == nullptr) {  
            SDL_LogError(SDL_LOG_CATEGORY_ERROR, "No rom selected");
            exit(1);
        }

        result->selectedFile = true;
        result->file = fileslist[0];
        
    },
    result,     // userdata: comes back as the first argument above
    window,  
    filters,
    1,
    nullptr,
    false);
}

int main() {
    SDL_Window* window; 
    bool done = false;
    
    SDL_Init(SDL_INIT_VIDEO);

    window = SDL_CreateWindow("Chippy Eight", 640, 480, SDL_WINDOW_VULKAN );
    if (window == nullptr) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create window: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (renderer == nullptr) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create renderer: %s\n", SDL_GetError());
        return 1;
    }

    FileDialogResult result = {
        .selectedFile = false,
        .file = "",
    };
    showFileDialog(window, &result);
    while (!result.selectedFile) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                done = true;
            }
        }
    }

    ChippyEight chippyeight(result.file);
    uint lastTime = SDL_GetTicks(), currentTime;
    const double actionsPerSecond = 60.0;
    const double actionInterval = 1.0 / actionsPerSecond;
    double timeAccumulator = 0.0;
    while (!done) {
        // Whatever I will see if this works when I get to a point where I can play games? Also I should just turn this into an update loop probably? update(double deltaTime)? 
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
                    done = true;
                }
            }

            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_RenderClear(renderer);
            
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            SDL_RenderDebugText(renderer, 100, 100, std::to_string(i).c_str());
            SDL_RenderPresent(renderer);
            
            auto opcode = 0; // chippyeight.fetchOpcode();
            switch (opcode >> 12) {
                case 0x1: 
                break;

                case 0x6:
                break;

                case 0x7:
                break;

                case 0xA:
                break;

                case 0xD:
                break;
            }
            timeAccumulator -= actionInterval;
        }

    }

    SDL_DestroyWindow(window);

    SDL_Quit();
    return 0;
}