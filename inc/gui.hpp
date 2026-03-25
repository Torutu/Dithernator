#ifndef GUI_HPP
#define GUI_HPP

#include <string>
#include <SDL2/SDL.h>

struct AppState {
    // Input image
    std::string inputPath;
    unsigned char* originalPixels  = nullptr;
    unsigned char* ditheredPixels  = nullptr;
    int imgWidth  = 0;
    int imgHeight = 0;

    // SDL textures for preview
    SDL_Texture* texOriginal  = nullptr;
    SDL_Texture* texDithered  = nullptr;

    std::string statusMsg = "Open an image to get started.";
    bool hasDithered = false;
};

// Returns false when user quits
bool runGUI();

// Open native Windows file dialog, returns chosen path or ""
std::string openFileDialog();

// Upload pixel data (grayscale, 1 channel) to an SDL_Texture
SDL_Texture* uploadGrayTexture(SDL_Renderer* renderer, unsigned char* pixels,
                               int w, int h);

#endif
