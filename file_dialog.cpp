// put this here incase I need it again at some point
#include <cstdlib>
#include <string>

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

void aaaa() {
    
    FileDialogResult result = {
        .selectedFile = false,
        .file = "",
    };
    showFileDialog(app.window, &result);
    while (!result.selectedFile) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                app.done = true;
            }
        }
    }
}