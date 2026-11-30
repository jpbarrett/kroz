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



// ui.hpp — HUD, text output, border (ports of KINGDOM1.INC / KINGDOM4.INC)
#pragma once
#include <cstdint>
#include <SDL2/SDL.h>

// ─── Text output (replaces Pascal print / gotoxy+write) ─────────────────────
void ui_print(int x, int y, const char* msg, uint8_t fg, uint8_t bg);
void ui_print_num(int y, int32_t num);  // HUD column number (cols 69-77)

// ─── Flash message — cycles colors until a key is pressed ───────────────────
void flash(int x, int y, const char* msg);

// Like flash(), but returns the raw SDL key that was pressed (Escape if the
// window is closed), for Y/N and A/B/C questions.
SDL_Keycode flash_key(int x, int y, const char* msg);

// Wait for any key and return it raw (Escape if the window is closed).
SDL_Keycode wait_raw_key();

// ─── Playfield border ────────────────────────────────────────────────────────
void border();
void restore_border();  // redraws only the bottom line

// ─── Right-panel HUD ─────────────────────────────────────────────────────────
void update_info();   // refresh score, level, gems, whips, teleports, keys
void draw_hud_labels(); // draw the static label text (Score, Level, etc.)

// ─── Title / difficulty-selection screen (port of Title() from KINGDOM3.INC) ──
// Clears the screen, shows the intro text and difficulty prompt, flashes the
// title bar until the player presses N/E/A/X/Space/Enter, then sets Difficulty.
void title_screen();

// ─── Screen initialization (port of Init_Screen from KINGDOM4.INC) ───────────
// Sets all game state for a new game. Does NOT call Level1() or display playfield.
void init_screen();
