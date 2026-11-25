// -------------------------------------------------------------------------
/*
* "Kroz" copyright 1987-2009 Apogee Software, Ltd. All rights reserved.
* "Kroz" is a registered trademark of Apogee Software, Ltd.
*
* This file is part of Kroz. Kroz is free software; you can redistribute
* it and/or modify it under the terms of the GNU General Public License
* as published by the Free Software Foundation; either version 2 of the
* License, or (at your option) any later version.
*
* This program is distributed in the hope that it will be useful, but
* WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
*
* See the GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License along
* with this program; if not, write to the Free Software Foundation, Inc.,
* 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
*
* Original Source: 1987-1990 Scott Miller
* Prepared for public release: 03/19/09 - Joe Siegler, Apogee Software, Ltd.
* C++ SDL2 port: 2025-2026 John Barrett
*/
// -------------------------------------------------------------------------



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
#include "level_select.hpp"
#include "data_dir.hpp"
#include <cstring>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

static void list_games() {
    printf("Available games (--game <key>):\n");
    for (int i = 0; i < level_set_count(); i++) {
        const LevelSet* s = level_set_at(i);
        printf("  %-10s %s (%d levels)\n", s->key, s->title, s->num_levels);
    }
}

int main(int argc, char* argv[]) {
    // ── Command line: --game <key>, --list-games ─────────────────────────────
    for (int i = 1; i < argc; i++) {
        if ((!strcmp(argv[i], "--game") || !strcmp(argv[i], "-g")) && i + 1 < argc) {
            const char* key = argv[++i];
            if (!select_level_set(key)) {
                fprintf(stderr, "Unknown game '%s'.\n", key);
                list_games();
                return 1;
            }
        } else if (!strcmp(argv[i], "--list-games")) {
            list_games();
            return 0;
        } else {
            fprintf(stderr, "Usage: %s [--game <key>] [--list-games]\n", argv[0]);
            return 1;
        }
    }

    game_data_init();   // web: load saved games / high scores from browser storage

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        g_level_set->title,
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
    title_screen();  // sets Difficulty and the game (G key); returns immediately if player quits
    define_levels(); // load the chosen game's random-level object counts
    SDL_SetWindowTitle(window, g_level_set->title);

    run_game();  // returns only when the player quits (Done == true)

    renderer_shutdown();
    audio_shutdown();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
#ifdef __EMSCRIPTEN__
    // Let the web page know the game has ended (see web/launcher.js).
    EM_ASM({ if (Module.onGameExit) Module.onGameExit(); });
#endif
    return 0;
}
