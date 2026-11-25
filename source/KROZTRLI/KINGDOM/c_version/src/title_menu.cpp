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



// title_menu.cpp — logo splash and main menu (ports of each game's Title).
// Screen contents come from title_screens_data.hpp, generated from the Pascal
// sources by assets/generate_title_screens.py.
#include "title_screens.hpp"
#include "title_screens_data.hpp"
#include "level_select.hpp"
#include "globals.hpp"
#include "renderer.hpp"
#include "audio.hpp"
#include "input.hpp"
#include <SDL2/SDL.h>
#include <cctype>
#include <cstdlib>
#include <cstring>

namespace {

const TitleScreens* screens() {
    const char* key = g_level_set->key;
    for (const TitleScreens& t : TITLE_SCREENS)
        if (std::strcmp(t.key, key) == 0) return &t;
    return &TITLE_SCREENS[0];
}

void draw_page(const TitlePage& p, int random_fg = 7) {
    draw_fill_rect(1, 1, 80, 25, p.bg);
    for (int i = 0; i < p.nruns; i++) {
        const TitleRun& r = p.runs[i];
        draw_string(r.x, r.y, r.text, r.random_fg ? (uint8_t)random_fg : r.fg, r.bg);
    }
}

// Next fresh key press (0 if none yet); SDLK_UNKNOWN never returned.
// Window close sets Done and returns SDLK_ESCAPE.
SDL_Keycode poll_key(Uint32 since) {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) { Done = true; return SDLK_ESCAPE; }
        if (ev.type == SDL_KEYDOWN && !ev.key.repeat &&
            SDL_TICKS_PASSED(ev.key.timestamp, since)) {
            SDL_Keycode k = ev.key.keysym.sym;
            switch (k) {                             // modifiers alone don't count
                case SDLK_LSHIFT: case SDLK_RSHIFT: case SDLK_LCTRL: case SDLK_RCTRL:
                case SDLK_LALT: case SDLK_RALT: case SDLK_LGUI: case SDLK_RGUI:
                case SDLK_CAPSLOCK: case SDLK_NUMLOCKCLEAR: continue;
                default: return k;
            }
        }
    }
    return 0;
}

// Show a page and flash its prompt on row 25 until a key is pressed.
void show_page(const TitlePage& p) {
    draw_page(p);
    const Uint32 since = SDL_GetTicks();
    clear_keys();
    uint8_t c = 13;
    while (!Done) {
        if (p.prompt) {
            c = (c >= 15) ? 13 : c + 1;              // Flash(): colours 13..15
            draw_string(p.prompt_x, 25, p.prompt, c, 0);
        }
        renderer_present();
        SDL_Delay(20);
        if (poll_key(since)) break;
    }
}

} // namespace

void title_logo() {
    const TitleScreens* t = screens();
    if (!t->logo) return;
    const Uint32 since = SDL_GetTicks();
    clear_keys();
    while (!Done) {
        draw_page(*t->logo, rand() % 15 + 1);      // col(random(15)+1, 7)
        renderer_present();
        for (int i = 0; i < 15 && !Done; i++) {      // delay(300), checking keys
            if (poll_key(since)) return;
            SDL_Delay(20);
        }
    }
}

void title_menu() {
    const TitleScreens* t = screens();
    MixUp = false;
    while (!Done) {
        draw_page(*t->menu);
        renderer_present();
        const Uint32 since = SDL_GetTicks();
        clear_keys();
        SDL_Keycode k = 0;
        while (!Done && !(k = poll_key(since))) SDL_Delay(15);
        if (Done) return;

        char ch = (k >= 32 && k < 127) ? (char)std::toupper((int)k) : 0;
        if (t->mixup_key) MixUp = (ch == 'R');       // if upcase(ch)='R' then MixUp:=true

        const TitleMenuItem* item = nullptr;
        for (int i = 0; ch && i < t->nitems; i++)
            if (std::strchr(t->items[i].keys, ch)) item = &t->items[i];
        if (item) {
            for (int i = 0; i < item->npages && !Done; i++) show_page(item->pages[i]);
            continue;
        }

        // 'B', Enter or any other key: begin the descent (the original's sound).
        for (int x = 100; x >= 20; x--)
            for (int y = 10; y >= 1; y--) { sound(x * y * y); if (y / 2) delay_ms(y / 2); }
        nosound();
        return;
    }
}
