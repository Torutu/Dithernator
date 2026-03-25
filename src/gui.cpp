#include "../inc/gui.hpp"
#include "../inc/minunDither.hpp"

// STB implementations are compiled in minunDither.cpp — include headers as declarations only
extern "C" {
    #include "../inc/stb_image.h"
    #include "../inc/stb_image_write.h"
}

#include "../inc/imgui/imgui.h"
#include "../inc/imgui/backends/imgui_impl_sdl2.h"
#include "../inc/imgui/backends/imgui_impl_sdlrenderer2.h"

#include <SDL2/SDL.h>
#include <filesystem>
#include <cstring>
#include <cstdlib>
#include <vector>
#include <iostream>

// Windows file dialog
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#endif

std::string openFileDialog() {
#ifdef _WIN32
    char filename[MAX_PATH] = "";
    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize  = sizeof(ofn);
    ofn.hwndOwner    = nullptr;
    ofn.lpstrFilter  = "Image Files\0*.jpg;*.jpeg;*.png;*.bmp\0All Files\0*.*\0";
    ofn.lpstrFile    = filename;
    ofn.nMaxFile     = MAX_PATH;
    ofn.Flags        = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    ofn.lpstrTitle   = "Open Image";
    if (GetOpenFileNameA(&ofn))
        return std::string(filename);
#endif
    return "";
}

SDL_Texture* uploadGrayTexture(SDL_Renderer* renderer, unsigned char* pixels,
                               int w, int h) {
    // Convert 1-channel grayscale to RGBA for SDL
    std::vector<uint8_t> rgba(w * h * 4);
    for (int i = 0; i < w * h; ++i) {
        uint8_t v   = pixels[i];
        rgba[i*4+0] = v;
        rgba[i*4+1] = v;
        rgba[i*4+2] = v;
        rgba[i*4+3] = 255;
    }

    SDL_Texture* tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                                         SDL_TEXTUREACCESS_STATIC, w, h);
    if (!tex) return nullptr;
    SDL_UpdateTexture(tex, nullptr, rgba.data(), w * 4);
    return tex;
}

static void freeAppTextures(AppState& s, SDL_Renderer* renderer) {
    (void)renderer;
    if (s.texOriginal) { SDL_DestroyTexture(s.texOriginal); s.texOriginal = nullptr; }
    if (s.texDithered) { SDL_DestroyTexture(s.texDithered); s.texDithered = nullptr; }
    if (s.originalPixels) { stbi_image_free(s.originalPixels); s.originalPixels = nullptr; }
    if (s.ditheredPixels) { free(s.ditheredPixels); s.ditheredPixels = nullptr; }
    s.hasDithered = false;
}

bool runGUI() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL_Init error: " << SDL_GetError() << "\n";
        return false;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Dithernator",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1100, 600,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
    );
    if (!window) {
        std::cerr << "SDL_CreateWindow error: " << SDL_GetError() << "\n";
        SDL_Quit();
        return false;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1,
        SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        std::cerr << "SDL_CreateRenderer error: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return false;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename  = nullptr; // don't write imgui.ini

    ImGui::StyleColorsDark();
    ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer2_Init(renderer);

    AppState state;
    bool running = true;

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_WINDOWEVENT &&
                event.window.event == SDL_WINDOWEVENT_CLOSE &&
                event.window.windowID == SDL_GetWindowID(window))
                running = false;
        }

        ImGui_ImplSDLRenderer2_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        // Full-screen ImGui window
        ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->WorkPos);
        ImGui::SetNextWindowSize(vp->WorkSize);
        ImGui::Begin("##main", nullptr,
            ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_NoMove       |
            ImGuiWindowFlags_NoBringToFrontOnFocus);

        // --- Toolbar ---
        if (ImGui::Button("Open Image")) {
            std::string path = openFileDialog();
            if (!path.empty() && hasValidImageExtension(path)) {
                freeAppTextures(state, renderer);
                int ch = 0;
                state.originalPixels = stbi_load(path.c_str(),
                    &state.imgWidth, &state.imgHeight, &ch, 1);
                if (state.originalPixels) {
                    state.inputPath   = path;
                    state.texOriginal = uploadGrayTexture(renderer,
                        state.originalPixels, state.imgWidth, state.imgHeight);
                    state.statusMsg   = "Loaded: " + path;
                } else {
                    state.statusMsg = "Failed to load image.";
                }
            } else if (!path.empty()) {
                state.statusMsg = "Unsupported file type.";
            }
        }

        ImGui::SameLine();

        bool canDither = (state.originalPixels != nullptr);
        if (!canDither) ImGui::BeginDisabled();
        if (ImGui::Button("Apply Dither")) {
            // Copy original pixels and apply dithering
            int total = state.imgWidth * state.imgHeight;
            if (state.ditheredPixels) { free(state.ditheredPixels); }
            state.ditheredPixels = (unsigned char*)malloc(total);
            memcpy(state.ditheredPixels, state.originalPixels, total);

            floydSteinbergDither(state.ditheredPixels,
                                 state.imgWidth, state.imgHeight, 1);

            if (state.texDithered) SDL_DestroyTexture(state.texDithered);
            state.texDithered = uploadGrayTexture(renderer,
                state.ditheredPixels, state.imgWidth, state.imgHeight);
            state.hasDithered  = true;
            state.statusMsg    = "Dithering applied.";
        }
        if (!canDither) ImGui::EndDisabled();

        ImGui::SameLine();

        bool canSave = state.hasDithered;
        if (!canSave) ImGui::BeginDisabled();
        if (ImGui::Button("Save")) {
            std::filesystem::path p(state.inputPath);
            std::string dir  = p.parent_path().string();
            std::string name = "Dithered_" + p.filename().string();
            std::string out  = dir.empty() ? name : dir + "/" + name;
            stbi_write_jpg(out.c_str(),
                state.imgWidth, state.imgHeight, 1,
                state.ditheredPixels, 100);
            state.statusMsg = "Saved: " + out;
        }
        if (!canSave) ImGui::EndDisabled();

        ImGui::SameLine();
        ImGui::TextDisabled("  |  %s", state.statusMsg.c_str());

        ImGui::Separator();

        // --- Image previews ---
        ImVec2 avail = ImGui::GetContentRegionAvail();
        float panelW = (avail.x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
        float panelH = avail.y - ImGui::GetFrameHeightWithSpacing();

        auto drawPanel = [&](const char* label, SDL_Texture* tex,
                              int imgW, int imgH, float pw, float ph) {
            ImGui::BeginGroup();
            ImGui::TextUnformatted(label);
            ImVec2 cursor = ImGui::GetCursorScreenPos();
            ImVec2 box    = {pw, ph - ImGui::GetTextLineHeightWithSpacing()};
            ImGui::GetWindowDrawList()->AddRectFilled(
                cursor, {cursor.x + box.x, cursor.y + box.y},
                IM_COL32(40, 40, 40, 255));

            if (tex && imgW > 0 && imgH > 0) {
                // Scale to fit keeping aspect ratio
                float scaleX = box.x / (float)imgW;
                float scaleY = box.y / (float)imgH;
                float scale  = (scaleX < scaleY) ? scaleX : scaleY;
                float dw = imgW * scale;
                float dh = imgH * scale;
                float ox = cursor.x + (box.x - dw) * 0.5f;
                float oy = cursor.y + (box.y - dh) * 0.5f;
                ImGui::GetWindowDrawList()->AddImage(
                    (ImTextureID)(intptr_t)tex,
                    {ox, oy}, {ox + dw, oy + dh});
            } else {
                ImVec2 center = {cursor.x + box.x * 0.5f,
                                 cursor.y + box.y * 0.5f};
                ImGui::GetWindowDrawList()->AddText(
                    {center.x - 30, center.y},
                    IM_COL32(120, 120, 120, 255), "No image");
            }
            ImGui::Dummy(box);
            ImGui::EndGroup();
        };

        drawPanel("Original",  state.texOriginal,
                  state.imgWidth, state.imgHeight, panelW, panelH);
        ImGui::SameLine();
        drawPanel("Dithered",  state.texDithered,
                  state.imgWidth, state.imgHeight, panelW, panelH);

        ImGui::End();

        // Render
        ImGui::Render();
        SDL_SetRenderDrawColor(renderer, 30, 30, 30, 255);
        SDL_RenderClear(renderer);
        ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), renderer);
        SDL_RenderPresent(renderer);
    }

    freeAppTextures(state, renderer);
    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return true;
}
