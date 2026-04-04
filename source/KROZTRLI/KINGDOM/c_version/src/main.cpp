// main.cpp — Kingdom of Kroz II SDL2 port entry point (Phase 4)
// Initializes SDL2 then hands off to run_game() for all gameplay.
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
#include "game.hpp"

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
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC |
        SDL_RENDERER_TARGETTEXTURE);
    if (!renderer) {
        // Fallback to software renderer (also requests target texture support)
        renderer = SDL_CreateRenderer(window, -1,
            SDL_RENDERER_SOFTWARE | SDL_RENDERER_TARGETTEXTURE);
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

    // ── Phase 4: full game loop ───────────────────────────────────────────────
    define_levels();
    title_screen();  // sets Difficulty; returns immediately if player quits

    run_game();  // returns only when the player quits (Done == true)

    renderer_shutdown();
    audio_shutdown();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
