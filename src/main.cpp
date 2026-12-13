#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_dialog.h>
#include <SDL3/SDL_messagebox.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_render.h>
#include <iostream>
#include <string>

#include "chippyeight.hpp"

struct App {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    bool done = false;
};

bool start(App& app) {
    SDL_Init(SDL_INIT_VIDEO);
    app.window = SDL_CreateWindow("Chippy Eight", 640, 480, SDL_WINDOW_VULKAN );
    if (app.window == nullptr) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create window: %s\n", SDL_GetError());
        return false;
    }

    app.renderer = SDL_CreateRenderer(app.window, nullptr);
    if (app.renderer == nullptr) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create renderer: %s\n", SDL_GetError());
        return false;
    }
    
    if (SDL_SetRenderVSync(app.renderer, 1) == false) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not enable VSync: %s\n", SDL_GetError());
        return false;
    };
    
    return true;
}

void update(App& app, ChippyEight& chippyeight){
    auto opcode = 0; // chippyeight.fetchOpcode(); disabled for testing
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
}

void render(App& app, const ChippyEight& chippyeight) {
    SDL_SetRenderDrawColor(app.renderer, 0, 0, 0, 255);
    SDL_RenderClear(app.renderer);
        
    SDL_SetRenderDrawColor(app.renderer, 255, 255, 255, 255);
    SDL_RenderPresent(app.renderer);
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
    const double actionsPerSecond = 700.0;
    const double actionInterval = 1.0 / actionsPerSecond;
    double timeAccumulator = 0.0;
    while (!app.done) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                app.done = true;
            }
        }
        
        // Whatever I will see if this works when I get to a point where I can play games? Also I should just turn this into an update loop probably? update(double deltaTime)? 
        currentTime = SDL_GetTicks();
        double deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;
        if (deltaTime > 0.25) {
            deltaTime = 0.25;
        }
        timeAccumulator += deltaTime;
        
        while (timeAccumulator >= actionInterval) {
            update(app, chippyeight);
            render(app, chippyeight);
            
            timeAccumulator -= actionInterval;
        }

    }

    SDL_DestroyRenderer(app.renderer);
    SDL_DestroyWindow(app.window);

    SDL_Quit();
    return 0;
}

