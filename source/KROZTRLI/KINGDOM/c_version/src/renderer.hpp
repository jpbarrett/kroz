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



// renderer.hpp — SDL2 text-mode renderer (80x25 grid, CP437 characters)
#pragma once
#include <SDL2/SDL.h>
#include <cstdint>

// ─── Screen geometry ────────────────────────────────────────────────────────
static constexpr int GLYPH_W  = 8;    // pixels per glyph (width)
static constexpr int GLYPH_H  = 16;   // pixels per glyph (height)
static constexpr int COLS     = 80;
static constexpr int ROWS     = 25;
static constexpr int SCALE    = 2;    // integer scale factor
static constexpr int WIN_W    = COLS * GLYPH_W * SCALE;  // 1280
static constexpr int WIN_H    = ROWS * GLYPH_H * SCALE;  // 800

// ─── CGA 16-color palette ───────────────────────────────────────────────────
// Index 0-7: standard CGA; 8-15: bright variants
extern const SDL_Color CGA_PALETTE[16];

// ─── Renderer lifecycle ─────────────────────────────────────────────────────
// Call once at startup; returns false on failure.
bool renderer_init(SDL_Window* window, SDL_Renderer* renderer);

// Set the window title (e.g. to the selected game's name).
void renderer_set_title(const char* title);

// Release font texture; call before SDL_Quit.
void renderer_shutdown();

// ─── Drawing primitives ─────────────────────────────────────────────────────
// Draw a single text cell at screen column x, row y (both 1-indexed, Pascal style).
// ch  = CP437 character byte
// fg  = foreground color index (0-15)
// bg  = background color index (0-7)
void draw_cell(int x, int y, uint8_t ch, uint8_t fg, uint8_t bg);

// Fill a rectangular region with a solid background color (no glyph).
void draw_fill_rect(int x1, int y1, int x2, int y2, uint8_t bg);

// Write a null-terminated string starting at (x, y) with given colors.
void draw_string(int x, int y, const char* s, uint8_t fg, uint8_t bg);

// Present the current frame.
void renderer_present();

// Clear the entire screen to black.
void renderer_clear();

// ─── Active color state (mirrors Pascal textcolor/textbackground) ───────────
// These are set by the game logic so individual draw_cell calls can use defaults.
extern uint8_t g_fg;   // current foreground color (0-15)
extern uint8_t g_bg;   // current background color (0-7)
