// main.cpp — Kingdom of Kroz II SDL2 port entry point (Phase 3)
// Initializes SDL2, creates window/renderer, loads level 1, and renders it.
#include <SDL2/SDL.h>
#include <cstdio>
#include "renderer.hpp"
#include "types.hpp"
#include "audio.hpp"
#include "input.hpp"
#include "globals.hpp"
#include "ui.hpp"
#include "playfield.hpp"
#include "levels.hpp"

int main(int /*argc*/, char* /*argv*/[]) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Kingdom of Kroz II",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WIN_W, WIN_H,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        // Fallback to software renderer
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer) {
        fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Scale renderer to always fill the window correctly when resized
    SDL_RenderSetLogicalSize(renderer, WIN_W, WIN_H);

    if (!renderer_init(window, renderer)) {
        fprintf(stderr, "renderer_init failed\n");
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    audio_init(); // failure is non-fatal; game runs silently

    // ── Phase 3: load and render a real level ────────────────────────────────
    define_levels();
    Difficulty = 8;
    Level = 1;
    init_screen();   // reset state, draw HUD labels
    border();        // draw playfield border
    next_level();    // load level 1 → populate PF[][]
    // Draw player at its starting position
    draw_cell(PX, PY, CH_PLAYER, 14, 0);
    display_playfield();
    update_info();
    renderer_present();

    bool running = true;
    while (running) {
        uint8_t k = get_key();
        if (k == KEY_QUIT) {
            running = false;
        }
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            if (ev.type == SDL_WINDOWEVENT &&
                ev.window.event == SDL_WINDOWEVENT_EXPOSED) {
                display_playfield();
                draw_cell(PX, PY, CH_PLAYER, 14, 0);
                update_info();
                renderer_present();
            }
        }
        SDL_Delay(16);
    }

    renderer_shutdown();
    audio_shutdown();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
