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



// input.cpp — keyboard input (port of KINGDOM4.INC GetKey)
#include "input.hpp"
#include "globals.hpp"
#include "audio.hpp"
#include <queue>
#include <cstdio>

// ─── Internal key queue ──────────────────────────────────────────────────────
// Holds at most 15 keys, like the PC BIOS keyboard buffer the original read
// from: extra presses (e.g. auto-repeat while a long animation plays) are
// dropped instead of replaying as a burst of moves afterwards.
static constexpr size_t KEY_QUEUE_MAX = 15;
static std::queue<uint8_t> s_key_queue;

// ─── Bad key sound (inner procedure from Pascal GetKey) ──────────────────────
static void bad_key_sound() {
    sound(540); delay_ms(40);
    for (int i = 0; i < 4; i++) {
        sound(100); delay_ms(15);
        nosound();  delay_ms(15);
    }
    nosound();
}

// ─── Shift + two arrows = diagonal ───────────────────────────────────────────
// For keyboards without Home/End/PgUp/PgDn or a numpad: hold Shift and press
// two perpendicular arrows (e.g. Shift+Up+Right = NE).  No waiting: the move
// happens when the second arrow goes down while the first is still held, and
// key repeat keeps moving diagonally.  Shift + a single arrow does nothing.
// The held arrow is read from SDL's keyboard state rather than tracked here,
// because the title screen consumes key events on its own.
static bool arrow_held(SDL_Scancode sc) {
    const Uint8* state = SDL_GetKeyboardState(nullptr);
    return state && state[sc];
}

static uint8_t shift_diagonal(SDL_Keycode sym) {
    bool vertical = (sym == SDLK_UP || sym == SDLK_DOWN);
    bool up = false, left = false;
    if (vertical) {
        up = (sym == SDLK_UP);
        bool l = arrow_held(SDL_SCANCODE_LEFT), r = arrow_held(SDL_SCANCODE_RIGHT);
        if (l == r) return KEY_NONE;           // no (or both) horizontal arrows held
        left = l;
    } else {
        left = (sym == SDLK_LEFT);
        bool u = arrow_held(SDL_SCANCODE_UP), d = arrow_held(SDL_SCANCODE_DOWN);
        if (u == d) return KEY_NONE;           // no (or both) vertical arrows held
        up = u;
    }
    if (up)  return left ? KEY_NW : KEY_NE;
    return left ? KEY_SW : KEY_SE;
}

// ─── Translate a single SDL keydown event to a Pascal keycode ─────────────────
// Returns KEY_NONE if the key should be ignored (bad key sound is played here).
static uint8_t translate_key(const SDL_KeyboardEvent& ev) {
    // Modifier-agnostic: ignore Caps Lock / Num Lock state where possible.
    SDL_Keycode sym = ev.keysym.sym;

    if ((ev.keysym.mod & KMOD_SHIFT) &&
        (sym == SDLK_UP || sym == SDLK_DOWN || sym == SDLK_LEFT || sym == SDLK_RIGHT))
        return shift_diagonal(sym);            // silently ignored until a pair is held

    switch (sym) {
        // ── 8-directional movement ──
        // Arrow keys
        case SDLK_UP:       return KEY_N;
        case SDLK_DOWN:     return KEY_S;
        case SDLK_RIGHT:    return KEY_E;
        case SDLK_LEFT:     return KEY_W;
        // Home/End/PgUp/PgDn
        case SDLK_HOME:     return KEY_NW;
        case SDLK_END:      return KEY_SW;
        case SDLK_PAGEUP:   return KEY_NE;
        case SDLK_PAGEDOWN: return KEY_SE;
        // Numpad (with numlock on SDL reports KP_1 etc.)
        case SDLK_KP_8:     return KEY_N;
        case SDLK_KP_2:     return KEY_S;
        case SDLK_KP_6:     return KEY_E;
        case SDLK_KP_4:     return KEY_W;
        case SDLK_KP_7:     return KEY_NW;
        case SDLK_KP_1:     return KEY_SW;
        case SDLK_KP_9:     return KEY_NE;
        case SDLK_KP_3:     return KEY_SE;
        // Also handle numpad with numlock off (SDL reports these as Home etc.
        // via scancode; SDLK_KP_1 handles numlock-on; already covered above)

        // ── Letter-key movement (UIOJKN M, keys — same as original) ──
        case SDLK_u: return KEY_NW;
        case SDLK_i: return KEY_N;
        case SDLK_o: return KEY_NE;
        case SDLK_j: return KEY_W;
        case SDLK_k: return KEY_E;
        case SDLK_n: return KEY_SW;
        case SDLK_m: return KEY_S;
        case SDLK_COMMA: return KEY_SE;

        // ── Commands ──
        case SDLK_w: return KEY_WHIP;
        case SDLK_t: return KEY_TELEPORT;
        case SDLK_p: return KEY_PAUSE;
        case SDLK_q: // fall through
        case SDLK_ESCAPE: return KEY_QUIT;
        case SDLK_s: return KEY_SAVE;
        case SDLK_r: return KEY_RESTORE;

        // ── FoundSet toggles — side effects handled below ──
        case SDLK_PLUS:
        case SDLK_KP_PLUS:
        case SDLK_EQUALS:   return KEY_SHOW_FOUND;
        case SDLK_MINUS:
        case SDLK_KP_MINUS: return KEY_HIDE_FOUND;

        // ── Confirmation input (raw ASCII, used by quit Y/N prompt) ──
        case SDLK_y: return 'y';  // 121 — note: 'y' not used for movement

        // ── Cheat codes (Difficulty == 9 only; game logic checks) ──
        case SDLK_LEFTPAREN:  return KEY_CHEAT_STAIRS;
        case SDLK_RIGHTPAREN: return KEY_CHEAT_MAX;

        // ── Modifier and lock keys: silent (Shift is used for Shift+arrow
        //    diagonals, so it mustn't buzz as a bad key) ──
        case SDLK_LSHIFT: case SDLK_RSHIFT:
        case SDLK_LCTRL:  case SDLK_RCTRL:
        case SDLK_LALT:   case SDLK_RALT:
        case SDLK_LGUI:   case SDLK_RGUI:
        case SDLK_MODE:   case SDLK_CAPSLOCK:
        case SDLK_NUMLOCKCLEAR: case SDLK_SCROLLLOCK:
            return KEY_NONE;

        default:
            bad_key_sound();
            return KEY_NONE;
    }
}

// ─── Public API ──────────────────────────────────────────────────────────────
void input_pump() {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            // Treat window-close as Quit key
            s_key_queue.push(KEY_QUIT);
        } else if (ev.type == SDL_KEYDOWN) {
            uint8_t k = translate_key(ev.key);
            if (k != KEY_NONE && s_key_queue.size() < KEY_QUEUE_MAX)
                s_key_queue.push(k);
        }
        // Ignore all other event types (mouse, window, etc.)
    }
}

bool keypressed() {
    // Pump before checking so callers don't need a separate pump call.
    input_pump();
    return !s_key_queue.empty();
}

uint8_t get_key() {
    input_pump();
    if (s_key_queue.empty()) return KEY_NONE;
    uint8_t k = s_key_queue.front();
    s_key_queue.pop();
    return k;
}

void clear_keys() {
    input_pump();
    while (!s_key_queue.empty()) s_key_queue.pop();
}
