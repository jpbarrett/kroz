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



// creatures.cpp — creature AI movement
// Ports of KINGDOM.PAS Move_Slow (329), Move_Medium (418), Move_Fast (507), Move_MBlock (589).
#include "creatures.hpp"
#include "player.hpp"
#include "effects.hpp"
#include "globals.hpp"
#include "types.hpp"
#include "renderer.hpp"
#include "audio.hpp"
#include "ui.hpp"
#include "level_select.hpp"
#include <cstdlib>
#include <algorithm>

// ─── Tile classification helpers ─────────────────────────────────────────────

// Tiles through which a creature "jumps" (moves 2 steps total).
// Matches Pascal case 1..3,6,13,14,17,19..25,28..37,39,41,42,44..47,
//                       52..56,58..63,65,66,67,75..80,224..231
static bool is_jump_tile(int t) {
    return (t >= 1  && t <= 3)  ||
           t == 6 || t == 13 || t == 14 || t == 17 ||
           (t >= 19 && t <= 25) ||
           (t >= 28 && t <= 37) ||
           t == 39 || t == 41 || t == 42 ||
           (t >= 44 && t <= 47) ||
           (t >= 52 && t <= 56) ||
           (t >= 58 && t <= 63) ||
           t == 65 || t == 66 || t == 67 ||
           (t >= 75 && t <= 80) ||
           (t >= 224 && t <= 231);
}

// Items a creature can overlap (stays there, plays grab_sound).
// Matches Pascal case 5,7..12,15,16,18,26,27,48..51,82,83
static bool is_item_tile(int t) {
    return t == 5 ||
           (t >= 7 && t <= 12) ||
           t == 15 || t == 16 || t == 18 ||
           t == 26 || t == 27 ||
           (t >= 48 && t <= 51) ||
           t == 82 || t == 83;
}

// Tiles that kill a creature on contact.
// Matches Pascal case 4,38,43,64
static bool is_blocker_tile(int t) {
    return t == 4 || t == 38 || t == 43 || t == 64;
}

// Clamp a signed coordinate to the valid 1-indexed playfield range.
static int clamp_x(int v) { return std::max(1, std::min(66, v)); }
static int clamp_y(int v) { return std::max(1, std::min(25, v)); }

// ─── Creature flicker ────────────────────────────────────────────────────────
// Kingdom, Caverns, Dungeons and Lost Adventures redraw slow creatures as Ä or
// A and medium ones as ö or Ö at random each move (Move_Slow / Move_Medium:
// "if random(2)=0 then Slow:=#142 else Slow:=#65").  Super Kroz doesn't.
static bool creatures_flicker() {
    return level_set_is("kingdom") || level_set_is("caverns") || level_set_is("dungeons") ||
           level_set_is("lost") || level_set_is("lost_demo");
}
static uint8_t slow_glyph() {
    if (creatures_flicker()) Slow_ch = (rand() % 2 == 0) ? (char)142 : (char)65;
    return (uint8_t)Slow_ch;
}
static uint8_t medium_glyph() {
    if (creatures_flicker()) Medium_ch = (rand() % 2 == 0) ? (char)148 : (char)153;
    return (uint8_t)Medium_ch;
}

// ─── Player-gem-drain helper ──────────────────────────────────────────────────
static void drain_gems(int amount, int sound_freq) {
    sound(sound_freq); delay_ms(25); nosound();
    Gems -= amount;
    if (Gems < 0) dead(true);
    ui_print_num(8, Gems);
}

// ─── move_slow ───────────────────────────────────────────────────────────────
// Port of KINGDOM.PAS Move_Slow (line 329).
void move_slow() {
    // Reset the slow-creature interval timer.
    if (T[6] > 0)
        T[1] = 0;                // SpeedTime active: move every tick
    else if (T[4] < 1)
        T[1] = STime;            // normal speed
    else
        T[1] = STime * 5;        // SlowTime active: much slower

    if (SNum < 1) return;

    for (int loop = 1; loop <= SNum; loop++) {
        if (Restart || Done) return;    // died (or quit) earlier in this loop
        do {  // "do-while-false" used as a structured goto-Continue block
            if (SX[loop] == 0) break;
            if (PF[SX[loop]][SY[loop]] != TILE_SLOW) {
                SX[loop] = 0;
                break;
            }

            // Erase creature from old cell
            PF[SX[loop]][SY[loop]] = TILE_NULL;
            draw_cell(SX[loop], SY[loop], ' ', 0, 0);

            // Step toward player
            XDir = 0; YDir = 0;
            if      (PX < SX[loop]) { SX[loop]--; XDir =  1; }
            else if (PX > SX[loop]) { SX[loop]++; XDir = -1; }
            if (!Sideways) {
                if      (PY < SY[loop]) { SY[loop]--; YDir =  1; }
                else if (PY > SY[loop]) { SY[loop]++; YDir = -1; }
            }

            int tile = PF[SX[loop]][SY[loop]];

            if (tile == TILE_NULL || (tile >= 68 && tile <= 74)) {
                // Land on empty cell / trigger tile
                PF[SX[loop]][SY[loop]] = TILE_SLOW;
                draw_cell(SX[loop], SY[loop], slow_glyph(), 12, 0);

            } else if (is_blocker_tile(tile)) {
                // Hit a blocker — creature dies, block erased, player scores.
                // Save position BEFORE zeroing SX so the draw goes to the right cell.
                int bx = SX[loop], by = SY[loop];
                PF[bx][by] = TILE_NULL;
                SX[loop] = 0;
                draw_cell(bx, by, ' ', 0, 0);
                Score++;
                sound_async({{800, 18}, {400, 20}});

            } else if (tile == TILE_PLAYER) {
                // Creature hit the player — drain 1 gem
                // The creature is used up; the player's tile stays (Pascal sets
                // only SX:=Null here).
                SX[loop] = 0;
                drain_gems(1, 400);

            } else if (is_item_tile(tile)) {
                // Creature overlaps an item — stays, plays grab sound
                PF[SX[loop]][SY[loop]] = TILE_SLOW;
                draw_cell(SX[loop], SY[loop], slow_glyph(), 12, 0);
                grab_sound();

            } else if (is_jump_tile(tile)) {
                // Jump through this tile (2 steps total)
                int nx = clamp_x(SX[loop] + XDir);
                int ny = clamp_y(SY[loop] + YDir);
                SX[loop] = (uint8_t)nx;
                SY[loop] = (uint8_t)ny;
                PF[SX[loop]][SY[loop]] = TILE_SLOW;
                draw_cell(SX[loop], SY[loop], slow_glyph(), 12, 0);

            } else {
                // Default: jump through anything else too
                int nx = clamp_x(SX[loop] + XDir);
                int ny = clamp_y(SY[loop] + YDir);
                SX[loop] = (uint8_t)nx;
                SY[loop] = (uint8_t)ny;
                PF[SX[loop]][SY[loop]] = TILE_SLOW;
                draw_cell(SX[loop], SY[loop], slow_glyph(), 12, 0);
            }
        } while (false);

        // Pascal CONTINUE: label — always executed each iteration
        if (rand() % 8 == 1) player_move();
    }
}

// ─── move_medium ─────────────────────────────────────────────────────────────
// Port of KINGDOM.PAS Move_Medium (line 418).
void move_medium() {
    if (T[6] > 0)
        T[2] = 0;
    else if (T[4] < 1)
        T[2] = MTime;
    else
        T[2] = MTime * 5;

    if (MNum < 1) return;

    for (int loop = 1; loop <= MNum; loop++) {
        if (Restart || Done) return;    // died (or quit) earlier in this loop
        do {
            if (MX[loop] == 0) break;
            if (PF[MX[loop]][MY[loop]] != TILE_MEDIUM) {
                MX[loop] = 0;
                break;
            }

            PF[MX[loop]][MY[loop]] = TILE_NULL;
            draw_cell(MX[loop], MY[loop], ' ', 0, 0);

            XDir = 0; YDir = 0;
            if      (PX < MX[loop]) { MX[loop]--; XDir =  1; }
            else if (PX > MX[loop]) { MX[loop]++; XDir = -1; }
            if (!Sideways) {
                if      (PY < MY[loop]) { MY[loop]--; YDir =  1; }
                else if (PY > MY[loop]) { MY[loop]++; YDir = -1; }
            }

            int tile = PF[MX[loop]][MY[loop]];

            if (tile == TILE_NULL || (tile >= 68 && tile <= 74)) {
                PF[MX[loop]][MY[loop]] = TILE_MEDIUM;
                draw_cell(MX[loop], MY[loop], medium_glyph(), 10, 0);

            } else if (is_blocker_tile(tile)) {
                int bx = MX[loop], by = MY[loop];
                PF[bx][by] = TILE_NULL;
                MX[loop] = 0;
                draw_cell(bx, by, ' ', 0, 0);
                Score += 2;
                sound_async({{800, 18}, {400, 20}});

            } else if (tile == TILE_PLAYER) {
                // The creature is used up; the player's tile stays (Pascal sets
                // only MX:=Null here).
                MX[loop] = 0;
                drain_gems(2, 600);

            } else if (is_item_tile(tile)) {
                PF[MX[loop]][MY[loop]] = TILE_MEDIUM;
                draw_cell(MX[loop], MY[loop], medium_glyph(), 10, 0);
                grab_sound();

            } else {
                // Jump (is_jump_tile or default)
                int nx = clamp_x(MX[loop] + XDir);
                int ny = clamp_y(MY[loop] + YDir);
                MX[loop] = (uint8_t)nx;
                MY[loop] = (uint8_t)ny;
                PF[MX[loop]][MY[loop]] = TILE_MEDIUM;
                draw_cell(MX[loop], MY[loop], medium_glyph(), 10, 0);
            }
        } while (false);

        if (rand() % 7 == 1) player_move();
    }
}

// ─── move_fast ───────────────────────────────────────────────────────────────
// Port of KINGDOM.PAS Move_Fast (line 507).
void move_fast() {
    if (T[6] > 0)
        T[3] = 0;
    else if (T[4] < 1)
        T[3] = FTime;
    else
        T[3] = FTime * 5;

    if (FNum < 1) return;

    for (int loop = 1; loop <= FNum; loop++) {
        if (Restart || Done) return;    // died (or quit) earlier in this loop
        do {
            if (FX[loop] == 0) break;
            if (PF[FX[loop]][FY[loop]] != TILE_FAST) {
                FX[loop] = 0;
                break;
            }

            PF[FX[loop]][FY[loop]] = TILE_NULL;
            draw_cell(FX[loop], FY[loop], ' ', 0, 0);

            XDir = 0; YDir = 0;
            if      (PX < FX[loop]) { FX[loop]--; XDir =  1; }
            else if (PX > FX[loop]) { FX[loop]++; XDir = -1; }
            if (!Sideways) {
                if      (PY < FY[loop]) { FY[loop]--; YDir =  1; }
                else if (PY > FY[loop]) { FY[loop]++; YDir = -1; }
            }

            int tile = PF[FX[loop]][FY[loop]];

            if (tile == TILE_NULL || (tile >= 68 && tile <= 74)) {
                PF[FX[loop]][FY[loop]] = TILE_FAST;
                draw_cell(FX[loop], FY[loop], (uint8_t)Fast_ch, 9, 0);

            } else if (is_blocker_tile(tile)) {
                int bx = FX[loop], by = FY[loop];
                PF[bx][by] = TILE_NULL;
                FX[loop] = 0;
                draw_cell(bx, by, ' ', 0, 0);
                Score += 3;
                sound_async({{800, 18}, {400, 20}});

            } else if (tile == TILE_PLAYER) {
                // The creature is used up; the player's tile stays (Pascal sets
                // only FX:=Null here).
                FX[loop] = 0;
                drain_gems(3, 800);

            } else if (is_item_tile(tile)) {
                PF[FX[loop]][FY[loop]] = TILE_FAST;
                draw_cell(FX[loop], FY[loop], (uint8_t)Fast_ch, 9, 0);
                grab_sound();

            } else {
                int nx = clamp_x(FX[loop] + XDir);
                int ny = clamp_y(FY[loop] + YDir);
                FX[loop] = (uint8_t)nx;
                FY[loop] = (uint8_t)ny;
                PF[FX[loop]][FY[loop]] = TILE_FAST;
                draw_cell(FX[loop], FY[loop], (uint8_t)Fast_ch, 9, 0);
            }
        } while (false);

        if (rand() % 6 == 1) player_move();
    }
}

// ─── move_mblock ─────────────────────────────────────────────────────────────
// Port of KINGDOM.PAS Move_MBlock (line 589).
// MBlock always moves toward the player.  When the destination is empty,
// it draws itself there and erases the previous cell (using BX+XDir trick).
// When blocked, it returns to its original position (no visual change).
void move_mblock() {
    T[8] = BTime;
    if (BNum < 1) return;

    for (int loop = 1; loop <= BNum; loop++) {
        if (Restart || Done) return;    // died (or quit) earlier in this loop
        do {
            if (BX[loop] == 0) break;
            if (PF[BX[loop]][BY[loop]] != TILE_MBLOCK) {
                BX[loop] = 0;
                break;
            }

            PF[BX[loop]][BY[loop]] = TILE_NULL;

            XDir = 0; YDir = 0;
            if      (PX < BX[loop]) { BX[loop]--; XDir =  1; }
            else if (PX > BX[loop]) { BX[loop]++; XDir = -1; }
            if (!Sideways) {
                if      (PY < BY[loop]) { BY[loop]--; YDir =  1; }
                else if (PY > BY[loop]) { BY[loop]++; YDir = -1; }
            }

            if (PF[BX[loop]][BY[loop]] == TILE_NULL) {
                // Move to empty cell.
                // BX+XDir = old position (clever erase formula — see Pascal comments).
                draw_cell(clamp_x(BX[loop] + XDir), clamp_y(BY[loop] + YDir), ' ', 0, 0);
                draw_cell(BX[loop], BY[loop], CH_MBLOCK, 6, 0);
                sound(20); delay_ms(1); nosound();
                PF[BX[loop]][BY[loop]] = TILE_MBLOCK;
            } else {
                // Blocked: step back to old position (BX+XDir = old pos).
                int ox = clamp_x(BX[loop] + XDir);
                int oy = clamp_y(BY[loop] + YDir);
                BX[loop] = (uint8_t)ox;
                BY[loop] = (uint8_t)oy;
                PF[BX[loop]][BY[loop]] = TILE_MBLOCK;
            }
        } while (false);

        if (rand() % 7 == 1) player_move();
    }
}
