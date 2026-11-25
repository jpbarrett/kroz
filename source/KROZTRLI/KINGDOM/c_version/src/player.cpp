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



// player.cpp — player movement and tile interaction
#include "player.hpp"
#include "effects.hpp"
#include "globals.hpp"
#include "types.hpp"
#include "renderer.hpp"
#include "ui.hpp"
#include "audio.hpp"
#include "input.hpp"
#include "playfield.hpp"
#include "levels.hpp"
#include "level_select.hpp"
#include "savegame.hpp"
#include <cstdlib>
#include <cctype>
#include <SDL2/SDL.h>

// ─── go ──────────────────────────────────────────────────────────────────────
// Actually moves the player: restores old cell, advances PX/PY, draws player.
// Port of KINGDOM1.INC Go.
void go(int xway, int yway, bool human) {
    // Sideways: ignore upward movement when not on rope and not OneMove
    if (Sideways && yway == -1 && !OneMove && Replacement != TILE_ROPE)
        return;

    int previous = Replacement;
    int old_x = PX, old_y = PY;

    // Restore the tile under the player at old position
    PF[PX][PY] = (uint8_t)Replacement;
    draw_cell(PX, PY, ' ', 0, 0);

    PX += xway;
    PY += yway;

    // Track what the new cell was (rope/cwall types are preserved under player)
    int new_tile = PF[PX][PY];
    if (new_tile >= TILE_CWALL1 && new_tile <= TILE_CWALL3)
        Replacement = new_tile;
    else if (new_tile == TILE_ROPE)
        Replacement = TILE_ROPE;
    else
        Replacement = TILE_NULL;

    // If we left a rope, redraw it at old position
    if (previous == TILE_ROPE) {
        draw_cell(old_x, old_y, CH_ROPE, 7, 0);
    }

    PF[PX][PY] = TILE_PLAYER;

    // Draw player (invisible if blindness active)
    if (T[5] < 1)
        draw_cell(PX, PY, CH_PLAYER, 14, 0);
    else
        draw_cell(PX, PY, ' ', 0, 0);

    if (!Sideways)
        foot_step();
    else if (Replacement != TILE_ROPE && human)
        foot_step();

    // Drain any key buffered during the move (mirrors Pascal read(kbd,ch))
    if (keypressed() && human)
        clear_keys();
}

// ─── move_rock ───────────────────────────────────────────────────────────────
// Push a rock two cells ahead in (xway, yway). Port of KINGDOM1.INC MoveRock.
void move_rock(int xway, int yway) {
    delay_ms(80);
    nosound();
    // Erase the rock at PX+xway, PY+yway
    draw_cell(PX + xway, PY + yway, ' ', 0, 0);
    // Draw rock at new position RX, RY
    draw_cell(RX, RY, CH_ROCK, 7, 0);
    PF[RX][RY] = TILE_ROCK;
    go(xway, yway, P_MOVE);
    SkipTime = 3001;
}

// ─── trigger_trap ─────────────────────────────────────────────────────────────
// Flash and optionally place tile i at the 8 cells surrounding the player.
// Port of KINGDOM1.INC Trigger_Trap.
static void trigger_trap(bool place, int i, uint8_t ch) {
    int px = PX, py = PY;
    int dx[] = {-1, 0, 1, 1, 1, 0,-1,-1};
    int dy[] = {-1,-1,-1, 0, 1, 1, 1, 0};
    for (int d = 0; d < 8; d++) {
        int tx = px + dx[d], ty = py + dy[d];
        if (tx < X_BOT || tx > X_TOP || ty < Y_BOT || ty > Y_TOP) continue;
        int t = PF[tx][ty];
        if (t == 0 || t == 32 || t == 33 || t == 37 || t == 39 || t == 41 ||
            t == 47 || (t >= 67 && t <= 74) || (t >= 224 && t <= 231)) {
            draw_cell(tx, ty, ch, 15, 0);
            if (place) PF[tx][ty] = (uint8_t)i;
        }
        delay_ms(5);
    }
}

// ─── reset_level_state ───────────────────────────────────────────────────────
// Timers and per-level flags reset before loading a level (stairs, restore).
void reset_level_state() {
    T[1]=5; T[2]=6; T[3]=7; T[8]=7;
    T[4]=0; T[5]=0; T[6]=0;
    GenNum = 0; TreeRate = -1; LavaFlow = false; EvapoRate = 0;
    MagicEWalls = false; HideLevel = false; HideOpenWall = false;
    HideRock = false; HideStairs = false; HideGems = false;
    HideMBlock = false; HideTrap = false; HideCreate = false;
    GravOn = false; GravRate = 0; GravCounter = 0;
    Bonus = 0; Sideways = false; Replacement = 0;
}

// ─── show_level_start_message ────────────────────────────────────────────────
// The flash shown when a level begins after the stairs (restored = false) or
// after restoring a saved game (restored = true), per game.
void show_level_start_message(bool restored) {
    if (level_set_is("return") || level_set_is("temple")) {
        if (Level == 20)
            flash(10, 25, "You've finally reached the deepest level of Kroz!");
        else
            flash(restored && level_set_is("temple") ? 17 : 16, 25, "Press any key to begin this level.");
    } else if (level_set_is("crusade")) {
        if (Level == 20 || Level == 25)
            flash(9, 25, "You've finally reached the deepest chamber of Kroz!");
        else
            flash(17, 25, "Press any key to begin this level.");
    } else if (!restored && level_set_is("caverns")) {    // CAVERNS5.INC: no generic prompt
        if (Level == 31)
            flash(9, 25, "You see a wonderful vision floating above the lava!");
        if (Level == 40)
            flash(16, 25, "You have found the Temple of Kroz!");
    } else if (!restored && level_set_is("dungeons")) {   // DUNGEON5.INC
        if (Level == 30)
            flash(9, 25, "You have finally reached the last dungeon of Kroz!");
    } else if (!restored && Level == 75)
        flash(9, 25, "You've finally reached the deepest chamber of Kroz!");
    else if (Sideways)
        flash(13, 25, "Press any key to begin this SIDEWAYS level.");
    else
        flash(17, 25, "Press any key to begin this level.");
}

// ─── Super Kroz helpers ──────────────────────────────────────────────────────
static bool sk()            { return level_set_is_super_kroz(); }
static bool sk_time_names() { return level_set_is("temple") || level_set_is("crusade"); }

// ─── super_kroz_goal_item ────────────────────────────────────────────────────
// Tile 24 in Return (Crown), Temple (Grail) and Crusade (Fountain of Youth).
// The item turns into the stairs down.  Crusade's level-20 Fountain is an
// illusion.  Ports of RETURN.PAS {Crown}, TEMPLE.PAS {Grail}, CRUSADE.PAS {Youth}.
static void super_kroz_goal_item(int xway, int yway) {
    const int gx = PX + xway, gy = PY + yway;
    const bool youth = level_set_is("crusade");

    auto shimmer = [&](auto draw) {
        for (int x = 1; x <= 24; x++)
            for (int y = 5; y >= 1; y--) {
                sound(x * 45 + y * 10); delay_ms(y * 3); nosound(); delay_ms(40);
                draw();
                renderer_present();
            }
    };

    if (youth && Level == 20) {               // "illusion found"
        shimmer([&] { draw_cell(gx, gy, CH_STAIRS, rand() % 16, rand() % 8); });
        PF[gx][gy] = TILE_STAIRS;
        draw_cell(gx, gy, CH_STAIRS, 16, 7);
        clear_keys();
        flash(4, 25, "Oh no, it was only an illusion! Where is the real Fountain?");
        clear_keys();
        flash(7, 25, "Your quest for the Fountain of Youth must continue...!");
        return;
    }

    const uint8_t glyph = youth ? CH_YOUTH : CH_CROWN;
    shimmer([&] { draw_cell(gx, gy, glyph, rand() % 16, rand() % 16); });
    draw_cell(gx, gy, CH_STAIRS, 16, youth ? 2 : 4);
    PF[gx][gy] = TILE_STAIRS;
    Score += youth ? 5000 : 2500;
    update_info();
    clear_keys();
    if (level_set_is("return"))
        flash(13, 25, "The Crown is finally yours--25,000 points!");
    else if (level_set_is("temple"))
        flash(10, 25, "The Holy Grail is finally yours--25,000 points!");
    else
        flash(10, 25, "You found the Fountain of Youth--50,000 points!");
}

// ─── hit ─────────────────────────────────────────────────────────────────────
// Whip hits the tile at (x, y). Port of KINGDOM4.INC Hit.
void hit(int x, int y, uint8_t ch) {
    int thing = (int)PF[x][y];

    // Flash animation: draw at a random color then present once per cell.
    // (The original Pascal loop was a CPU-speed busy-wait; vsync makes it slow.)
    draw_cell(x, y, ch, rand() % 16, 0);
    renderer_present();

    switch (thing) {
        case 1: case 2: case 3:
            PF[x][y] = 0;
            draw_cell(x, y, ' ', 0, 0);
            Score += thing;
            sound(400); delay_ms(20); sound(90);
            break;
        case 4: case 19: case 20: case 252: {
            int i2 = WhipPower;
            if (thing == 19) i2 = 8;
            uint8_t display_ch = (thing == 4) ? CH_BLOCK : (thing == 19) ? CH_FOREST : CH_TREE;
            uint8_t dfg = (thing == 20 || thing == 252) ? 6 : (thing == 19) ? 2 : 6;
            uint8_t dbg = (thing == 20 || thing == 252) ? 2 : 0;
            if (sk() && thing == 19) { dfg = 6; dbg = 2; }   // Super Kroz: Forest drawn like Tree
            if (rand() % 7 < i2) {
                draw_cell(x, y, ' ', 0, 0);
                PF[x][y] = 0;
                sound(90);
            } else {
                sound(130); delay_ms(25); sound(90);
                draw_cell(x, y, display_ch, dfg, dbg);
            }
            break;
        }
        case 6:   draw_cell(x, y, CH_STAIRS,  15, 7); break;
        case 10: case 15: case 16: case 18: case 36:
        case 48: case 49: case 50: case 51:
            PF[x][y] = 0;
            draw_cell(x, y, ' ', 0, 0);
            sound(400); delay_ms(20); sound(90);
            if (thing == 36) { add_score(36); GenNum--; }
            break;
        case 5:  draw_cell(x, y, CH_WHIP,      15, 0); break;
        case 7:  draw_cell(x, y, CH_CHEST,      14, 4); break;
        case 8:  draw_cell(x, y, CH_SLOWTIME,   11, 0); break;
        case 9:  draw_cell(x, y, CH_GEM,  (uint8_t)GemColor, 0); break;
        case 11: draw_cell(x, y, CH_TELEPORT,   13, 0); break;
        case 12: draw_cell(x, y, CH_KEY,        12, 0); break;
        case 13: draw_cell(x, y, CH_DOOR,        3, 5); break;
        case 14: case 52: case 53: draw_cell(x, y, CH_WALL, 6, 0); break;
        case 54: draw_cell(x, y, CH_WALL, 7, 0); break;
        case 17: draw_cell(x, y, CH_RIVER,  9, 1); break;
        case 21: draw_cell(x, y, CH_BOMB,  15, 0); break;
        case 22: draw_cell(x, y, CH_LAVA,  12, 4); break;
        case 23: draw_cell(x, y, CH_PIT,    7, 0); break;
        case 24: draw_goal_item(x, y); break;
        case 25: draw_cell(x, y, CH_TUNNEL, 15, 0); break;
        case 26: draw_cell(x, y, CH_FREEZE, 11, 0); break;
        case 27: draw_cell(x, y, CH_NUGGET, 14, 0); break;
        case 28: case 29: case 30: case 31: case 33: case 37: case 39:
        case 41: case 44: case 67:
        case 224: case 225: case 226: case 227: case 228: case 229: case 230: case 231:
            draw_cell(x, y, ' ', 0, 0); break;
        case 32:
            PF[x][y] = 0; draw_cell(x, y, ' ', 0, 0); break;
        case 34: draw_cell(x, y, CH_ZAP,      12, 0); break;
        case 35: draw_cell(x, y, CH_CREATE,   14, 0); break;  // CH_CHANCE
        case 42: draw_cell(x, y, CH_TABLET,    9, 0); break;
        case 45: draw_cell(x, y, CH_CHANCE,   15, 0); break;
        case 58: case 59: case 60: draw_cell(x, y, CH_OSPELL1, 11, 0); break;
        case 66:
            draw_cell(x, y, CH_EWALL, 12, 4); break;
        case 47: case 55: case 56: case 57: case 61: case 62: case 63:
        case 68: case 69: case 70: case 71: case 72: case 73: case 74:
            draw_cell(x, y, ' ', 0, 0); break;
        case 76: case 77: case 78: case 79: case 80:
            draw_cell(x, y, CH_DROPROPE, 7, 0); break;
        case 75: draw_cell(x, y, CH_ROPE,  7, 0); break;
        case 81: draw_cell(x, y, CH_AMULET, 15, 5); break;
        case 82: draw_cell(x, y, CH_SHOOTRIGHT, 7, 0); break;
        case 83: draw_cell(x, y, CH_SHOOTLEFT,  7, 0); break;
        case 46: {
            // Statue: random chance to destroy
            for (int i2 = 3000; i2 >= 20; i2--) sound(rand() % i2);
            sound(90);
            if (rand() % 50 < WhipPower) {
                draw_cell(x, y, ' ', 0, 0); PF[x][y] = 0;
                for (int i2 = 1; i2 <= 3200; i2++) sound(rand() % 5000);
                for (int i2 = 18900; i2 >= 20; i2--) sound(rand() % i2);
                nosound();
                Score += 10; T[9] = -1;
                update_info(); clear_keys();
                flash(7, 25, "You've destroyed the Statue!  Your Gems are now safe.");
                sound(90);
            } else {
                draw_cell(x, y, CH_STATUE, 15, 6);
            }
            break;
        }
        case 65: // Rock
            if (rand() % 30 < WhipPower) {
                draw_cell(x, y, ' ', 0, 0); PF[x][y] = 0;
                sound(90); Score += 100; update_info();
            } else {
                sound(90);
                draw_cell(x, y, CH_ROCK, 7, 0);
            }
            break;
        case 38: case 43: case 64: // MBlock, ZBlock, GBlock
            if (rand() % 7 < WhipPower) {
                draw_cell(x, y, ' ', 0, 0); PF[x][y] = 0;
                sound(90); add_score(38);
            } else {
                sound(130); delay_ms(25); sound(90);
                draw_cell(x, y, CH_BLOCK, (thing == 64) ? 7 : 6, 0);
            }
            break;
        case 0: draw_cell(x, y, ' ', 0, 0); break;
        default: {
            if (sk()) {
                // Super Kroz Hit: the whip destroys letters/punctuation.
                PF[x][y] = 0;
                draw_cell(x, y, ' ', 0, 0);
                for (int i2 = 1500; i2 >= 20; i2 -= 15) sound(rand() % i2);
                sound(90);
            } else {
                draw_cell(x, y, (uint8_t)toupper((char)thing), 15, 6);
            }
            break;
        }
    }
}

// ─── shoot_right ─────────────────────────────────────────────────────────────
// Port of KINGDOM4.INC Shoot_Right.
void shoot_right(int xway, int yway, bool human) {
    go(xway, yway, human);
    int x = PX;
    sound(x + 30);
    x++;
    while (x <= X_TOP) {                 // Pascal: while (x<66) -> up to column 65
        int t = PF[x][PY];
        if (t == 4 || t == 6 || t == 13 || t == 14 || t == 22 || t == 25 ||
            t == 31 || t == 36 || t == 38 || t == 42 || t == 43 || t == 46 ||
            (t >= 52 && t <= 54) || (t >= 64 && t <= 66) || t == 81)
            break;
        // Flash the spear
        for (int b = 0; b < 8; b++) draw_cell(x, PY, 196, rand() % 16, 0);
        draw_cell(x, PY, 196, 15, 0);
        // Clear destructible tiles
        if (!(t == 0 || t == 17 || t == 23 || (t >= 28 && t <= 30) ||
              t == 32 || t == 33 || t == 37 || t == 39 || t == 41 || t == 44 ||
              t == 47 || (t >= 55 && t <= 57) || (t >= 61 && t <= 63) ||
              (t >= 67 && t <= 75))) {
            sound(300); delay_ms(10);
            PF[x][PY] = (t >= 1 && t <= 3) ? 32 : 0;
        }
        sound(x + 30);
        // Restore cell display
        switch (PF[x][PY]) {
            case 17: draw_cell(x, PY, CH_RIVER, 9, 1); break;
            case 23: draw_cell(x, PY, CH_PIT,   7, 0); break;
            case 75: draw_cell(x, PY, CH_ROPE,  7, 0); break;
            default: draw_cell(x, PY, ' ', 0, 0); break;
        }
        x++;
    }
    nosound();
    if (!found_has(g_FoundSet, 82)) {
        found_add(g_FoundSet, 82);
        flash(20, 25, "You triggered a Magic Spear!");
    } else {
        clear_keys();
    }
}

// ─── shoot_left ──────────────────────────────────────────────────────────────
// Port of KINGDOM4.INC Shoot_Left.
void shoot_left(int xway, int yway, bool human) {
    go(xway, yway, human);
    int x = PX;
    sound(x + 30);
    x--;
    while (x >= X_BOT) {                 // Pascal: while (x>1) -> down to column 2
        int t = PF[x][PY];
        if (t == 4 || t == 6 || t == 13 || t == 14 || t == 22 || t == 25 ||
            t == 31 || t == 36 || t == 38 || t == 42 || t == 43 || t == 46 ||
            (t >= 52 && t <= 54) || (t >= 64 && t <= 66) || t == 81)
            break;
        for (int b = 0; b < 8; b++) draw_cell(x, PY, 196, rand() % 16, 0);
        draw_cell(x, PY, 196, 15, 0);
        if (!(t == 0 || t == 17 || t == 23 || (t >= 28 && t <= 30) ||
              t == 32 || t == 33 || t == 37 || t == 39 || t == 41 || t == 44 ||
              t == 47 || (t >= 55 && t <= 57) || (t >= 61 && t <= 63) ||
              (t >= 67 && t <= 75))) {
            sound(300); delay_ms(10);
            PF[x][PY] = (t >= 1 && t <= 3) ? 32 : 0;
        }
        sound(x + 30);
        switch (PF[x][PY]) {
            case 17: draw_cell(x, PY, CH_RIVER, 9, 1); break;
            case 23: draw_cell(x, PY, CH_PIT,   7, 0); break;
            case 75: draw_cell(x, PY, CH_ROPE,  7, 0); break;
            default: draw_cell(x, PY, ' ', 0, 0); break;
        }
        x--;
    }
    nosound();
    if (!found_has(g_FoundSet, 83)) {
        found_add(g_FoundSet, 83);
        flash(20, 25, "You triggered a Magic Spear!");
    } else {
        clear_keys();
    }
}

// ─── game_move ───────────────────────────────────────────────────────────────
// Handle the tile at (PX+xway, PY+yway) when the player tries to step there.
// Port of KINGDOM5.INC Move.
void game_move(int xway, int yway, bool human) {
    // Sideways levels: block upward movement unless on rope or heading to rope
    if (Sideways && yway == -1 && Replacement != TILE_ROPE) {
        int dest = PF[PX + xway][PY + yway];
        if (dest < 75 || dest > 80)
            goto JUMP_END;
    }

    // Out-of-bounds check
    if ((PX + xway < X_BOT) || (PX + xway > X_TOP) ||
        (PY + yway < Y_BOT) || (PY + yway > Y_TOP)) {
        if (human) {
            static_sound(); add_score(20); clear_keys();
            if (!found_has(g_FoundSet, 0)) {
                found_add(g_FoundSet, 0);
                flash(16, 25, "An Electrified Wall blocks your way.");
            }
        }
        return;
    }

    {
        int spot = PF[PX + xway][PY + yway];
        switch (spot) {
            case 0:   go(xway, yway, human); break;

            case 1: case 2: case 3:
                Gems -= spot;
                if (Gems < 0) dead(true);
                add_score(spot);
                sound(200 + 200 * spot); delay_ms(25); nosound();
                go(xway, yway, human);
                if (keypressed()) clear_keys();
                break;

            case 4: case 43: case 64:
                if (human) {
                    block_sound(); add_score(4); clear_keys();
                    if (!found_has(g_FoundSet, 4)) {
                        found_add(g_FoundSet, 4);
                        if (sk()) flash(18, 25, "A Crumbled Wall blocks your way.");
                        else      flash(17, 25, "A Breakable Wall blocks your way.");
                    }
                }
                break;

            case 5: // Whip
                go(xway, yway, human);
                grab_sound(); Whips++; add_score(5);
                if (!found_has(g_FoundSet, 5)) {
                    found_add(g_FoundSet, 5);
                    flash(26, 25, "You found a Whip.");
                }
                break;

            case 6: // Stairs
            {
                go(xway, yway, human);
                clear_keys();

                if (Level == g_level_set->num_levels) {
                    end_routine();
                    return;
                }

                if (MixUp) Level = rand() % g_level_set->mixup_range + 2;
                else Level++;
                add_score(6);
                if (!found_has(g_FoundSet, 6)) {
                    found_add(g_FoundSet, 6);
                    flash(14, 25, "Stairs take you to the next lower level.");
                    clear_keys();
                }
                foot_step();
                // Clear per-level flags from FoundSet
                for (int f : {0,8,15,17,19,20,21,22,26,28,36,66})
                    found_remove(g_FoundSet, f);
                reset_level_state();

                // Loads the level; next_level() also applies the game's
                // post-load special conditions (e.g. Kingdom L9 trees, L15 lava).
                level_transition();

                // Save checkpoint
                I_Score = Score; I_Gems = Gems; I_Whips = Whips;
                I_Teleports = Teleports; I_Keys = Keys;
                I_WhipPower = WhipPower; I_Difficulty = Difficulty;
                I_PX = PX; I_PY = PY; I_FoundSet = g_FoundSet;

                show_level_start_message(false);
                break;
            }

            case 7: // Chest
            {
                go(xway, yway, human);
                for (int xb = 3; xb <= 42; xb++)
                    for (int yb = 3; yb <= 42; yb++) { sound(xb * yb); delay_ms(1); }
                nosound();
                int w = rand() % 3 + 2;
                int g = rand() % Difficulty + 2;
                Whips += w; Gems += g; add_score(7);
                clear_keys();
                char buf[64];
                snprintf(buf, sizeof(buf), "You found %d gems and %d whips inside the chest!", g, w);
                flash(11, 25, buf);
                restore_border();
                break;
            }

            case 8: // SlowTime
                go(xway, yway, human);
                add_score(5);
                for (int x = 7; x >= 1; x--) { sound(x*50+300); delay_ms(x*10+40); } nosound();
                T[4] = 70; T[6] = 0;
                if (!found_has(g_FoundSet, 8)) {
                    found_add(g_FoundSet, 8);
                    if (sk_time_names())  flash(18, 25, "You activated a Slow Time spell.");
                    else if (sk())        flash(16, 25, "You activated a Slow Creature spell.");
                    else                  flash(18, 25, "You activated a Slow Creature spell.");
                }
                break;

            case 9: // Gem
                go(xway, yway, human);
                grab_sound(); Gems++; add_score(9);
                if (!found_has(g_FoundSet, 9)) {
                    found_add(g_FoundSet, 9);
                    flash(15, 25, "Gems give you both points and strength.");
                }
                break;

            case 10: // Invisible (blindness)
                go(xway, yway, human);
                add_score(10);
                for (int x = 0; x < 4; x++) { sound(600); delay_ms(50); nosound(); delay_ms(50); }
                nosound();
                draw_cell(PX, PY, ' ', 0, 0);
                T[5] = 35;
                if (!found_has(g_FoundSet, 10)) {
                    found_add(g_FoundSet, 10);
                    flash(16, 25, "Oh no, a temporary Blindness Potion!");
                }
                break;

            case 11: // Teleport scroll
                go(xway, yway, human);
                grab_sound(); Teleports++; add_score(11);
                if (!found_has(g_FoundSet, 11)) {
                    found_add(g_FoundSet, 11);
                    flash(20, 25, "You found a Teleport scroll.");
                }
                break;

            case 12: // Key
                go(xway, yway, human);
                Keys++; grab_sound(); update_info();
                if (!found_has(g_FoundSet, 12)) {
                    found_add(g_FoundSet, 12);
                    flash(22, 25, "Use Keys to unlock doors.");
                }
                break;

            case 13: // Door
                if (human) {
                    if (Keys < 1) {
                        for (int x = 0; x < 15; x++) { sound(rand()%99+30); delay_ms(15); nosound(); delay_ms(15); }
                        if (sk()) {
                            // Super Kroz: warn only the first time
                            clear_keys();
                            if (!found_has(g_FoundSet, 13)) {
                                found_add(g_FoundSet, 13);
                                flash(18, 25, "To pass the Door you need a Key.");
                            }
                        } else {
                            flash(18, 25, "To pass the Door you need a Key.");
                        }
                    } else if (sk()) {
                        // Super Kroz: the door opens silently
                        Keys--;
                        add_score(11);
                        for (int x = 10; x <= 90; x++) { sound(x); delay_ms(15); }
                        nosound();
                        clear_keys();
                        go(xway, yway, human);
                    } else {
                        Keys--;
                        add_score(11);
                        for (int x = 10; x <= 90; x++) { sound(x); delay_ms(15); }
                        go(xway, yway, human);
                        clear_keys();
                        if (!found_has(g_FoundSet, 13)) {
                            found_add(g_FoundSet, 13);
                            flash(12, 25, "The Door opens!  (One of your Keys is used.)");
                        } else clear_keys();
                        if (Level == 75 && PX == 33 && PY == 14)
                            flash(13, 25, "You unlock the door to the Sacred Temple!");
                    }
                }
                break;

            case 14: // Wall
            case 17: // River
                if (human) {
                    if (spot == 14) block_sound();
                    else { for (int x = 1; x <= 500; x++) sound(rand() % (x*2+200)+x); nosound(); }
                    add_score(14); clear_keys();
                    if (!found_has(g_FoundSet, spot)) {
                        found_add(g_FoundSet, spot);
                        if (spot == 14) flash(20, 25, "A Solid Wall blocks your way.");
                        else            flash(18, 25, "You cannot travel through Water.");
                    }
                }
                break;

            case 15: // SpeedTime
                go(xway, yway, human);
                add_score(15);
                for (int x = 1; x <= 7; x++) { sound(x*50+300); delay_ms(x*10+40); } nosound();
                T[6] = 50; T[4] = 0;
                if (!found_has(g_FoundSet, 15)) {
                    found_add(g_FoundSet, 15);
                    if (sk_time_names())  flash(18, 25, "You activated a Speed Time spell.");
                    else                  flash(16, 25, "You activated a Speed Creature spell.");
                }
                break;

            case 16: // Trap (teleport trap)
            {
                go(xway, yway, human);
                add_score(16);
                for (int x = 0; x < 50; x++) {
                    draw_cell(PX, PY, CH_PLAYER, rand()%16, rand()%8);
                }
                draw_cell(PX, PY, ' ', 0, 0);
                PF[PX][PY] = 0; PX = 0;
                while (PX == 0) {
                    int nx = rand() % X_SIZE + X_BOT;
                    int ny = rand() % Y_SIZE + Y_BOT;
                    if (PF[nx][ny] == 0) { PX = nx; PY = ny; PF[PX][PY] = TILE_PLAYER; }
                }
                for (int x = 0; x < 50; x++) {
                    draw_cell(PX, PY, CH_PLAYER, rand()%16, rand()%8);
                }
                if (T[5] < 1) draw_cell(PX, PY, CH_PLAYER, 14, 0);
                else          draw_cell(PX, PY, ' ', 0, 0);
                Replacement = 0;
                clear_keys();
                if (!found_has(g_FoundSet, 16)) {
                    found_add(g_FoundSet, 16);
                    flash(19, 25, "You activated a Teleport trap!");
                }
                break;
            }

            case 18: // Power ring
                go(xway, yway, human);
                WhipPower++;
                for (int x = 3; x <= 35; x++) for (int y = 45; y <= 52; y++) {
                    sound(x * y); delay_ms(7); nosound(); delay_ms(15);
                    draw_cell(PX, PY, CH_PLAYER, rand()%8, rand()%8);
                }
                draw_cell(PX, PY, CH_PLAYER, 14, 0);
                add_score(15);
                if (sk()) flash(22, 25, "An increase Whip Power Ring!");
                else      flash(9, 25, "A Power Ring--your whip is now a little stronger!");
                break;

            case 19: // Forest
            case 20: // Tree
                if (human) {
                    block_sound(); add_score(4); clear_keys();
                    if (!found_has(g_FoundSet, spot)) {
                        found_add(g_FoundSet, spot);
                        if (spot == 19) flash(14, 25, "You cannot travel through forest terrain.");
                        else            flash(24, 25, "A tree blocks your way.");
                    }
                }
                break;

            case 21: // Bomb
            {
                go(xway, yway, human);
                for (int i = 70; i <= 600; i++) { sound(i*2); delay_ms(3); }
                for (int i = 5000; i >= 20; i--) sound(rand()%i);
                int xl2=0, xr2=0, yl2=0, yr2=0;
                for (int width = 1; width <= 4; width++) {
                    sound(30);
                    if (PX-width >= X_BOT) xl2 = width;   // Pascal: PX-width>1
                    if (PX+width <= X_TOP) xr2 = width;   // Pascal: PX+width<66
                    if (PY-width >= Y_BOT) yl2 = width;   // Pascal: PY-width>1
                    if (PY+width <= Y_TOP) yr2 = width;   // Pascal: PY+width<25
                    for (int x = PX-xl2; x <= PX+xr2; x++)
                        for (int y = PY-yl2; y <= PY+yr2; y++) {
                            int t2 = PF[x][y];
                            if (t2 <= 4 || t2 == 13 || t2 == 16 || t2 == 19 ||
                                (t2 >= 28 && t2 <= 32) || t2 == 33 || (t2 >= 35 && t2 <= 39) ||
                                t2 == 43 || t2 == 45 || (t2 >= 48 && t2 <= 51) || t2 == 64 ||
                                t2 == 67 || (t2 >= 68 && t2 <= 74) || (t2 >= 224 && t2 <= 231))
                                draw_cell(x, y, 219, 12, 0);
                        }
                }
                delay_ms(100);
                xl2=0; xr2=0; yl2=0; yr2=0;
                for (int width = 1; width <= 4; width++) {
                    if (PX-width >= X_BOT) xl2 = width;   // Pascal: PX-width>1
                    if (PX+width <= X_TOP) xr2 = width;   // Pascal: PX+width<66
                    if (PY-width >= Y_BOT) yl2 = width;   // Pascal: PY-width>1
                    if (PY+width <= Y_TOP) yr2 = width;   // Pascal: PY+width<25
                    for (int x = PX-xl2; x <= PX+xr2; x++)
                        for (int y = PY-yl2; y <= PY+yr2; y++) {
                            int t2 = PF[x][y];
                            if (t2 <= 4 || t2 == 13 || t2 == 16 || t2 == 19 ||
                                (t2 >= 28 && t2 <= 32) || t2 == 33 || (t2 >= 35 && t2 <= 39) ||
                                t2 == 43 || t2 == 45 || (t2 >= 48 && t2 <= 51) || t2 == 64 ||
                                t2 == 67 || (t2 >= 68 && t2 <= 74) || (t2 >= 224 && t2 <= 231)) {
                                draw_cell(x, y, ' ', 0, 0);
                                if (PF[x][y] >= 1 && PF[x][y] <= 3) Score += PF[x][y];
                                PF[x][y] = 0;
                            }
                        }
                }
                nosound();
                update_info(); clear_keys();
                if (!found_has(g_FoundSet, 21)) {
                    found_add(g_FoundSet, 21);
                    flash(20, 25, "You activated a Magic Bomb!");
                }
                break;
            }

            case 22: // Lava
                go(xway, yway, human);
                Gems -= 10;
                delay_ms(200);
                if (Gems < 0) { Gems = 0; add_score(22); dead(true); }
                else add_score(22);
                clear_keys();
                if (!found_has(g_FoundSet, 22)) {
                    found_add(g_FoundSet, 22);
                    flash(8, 25, "Oooooooooooooooooooh!  Lava hurts!  (Lose 10 Gems.)");
                }
                break;

            case 23: // Pit
                go(xway, yway, human);
                clear_keys();
                flash(22, 25, "Oh no, a Bottomless Pit!");
            {
                // The fall (KINGDOM5.INC / RETURN.PAS {Pit}): brown walls around a
                // black shaft; the player drops down it 16 times, faster each
                // time, with a falling tone; "<--- HALF WAY!!!" on the 8th fall
                // (not in Super Kroz); then a "_" splat and a burst of noise.
                draw_fill_rect(X_BOT, Y_BOT, X_TOP, Y_TOP, 6);   // window(2,2,65,24) bak(6)
                draw_fill_rect(32, 2, 36, 24, 0);                // window(32,2,36,24) bak(0)
                int freq = 3000;
                for (int i = 1; i <= 16 && !Done; i++) {
                    if (!sk()) {
                        if (i == 8)      draw_string(38, 12, "<--- HALF WAY!!!", 15, 6);
                        else if (i == 9) draw_string(38, 12, "                ", 15, 6);
                    }
                    for (int y = 2; y <= 24; y++) {
                        freq -= 8;
                        sound(freq);
                        draw_cell(34, y, CH_PLAYER, 14, 0);
                        Uint32 t0 = SDL_GetTicks();
                        renderer_present();
                        int left = (52 - 3 * i) - (int)(SDL_GetTicks() - t0);   // delay(52-3*i)
                        if (left > 0) delay_ms(left);
                        draw_cell(34, y, ' ', 0, 0);
                    }
                    nosound();
                }
                draw_cell(34, 24, '_', 14, 0);
                renderer_present();
                for (int i = 200; i > 0; i--) { sound(rand() % (i * 40) + 20); delay_ms(2); }   // splat noise
                nosound();
                clear_keys();
            }
                flash(29, 1, sk() ? "* SPLAT! *" : "* SPLAT!! *");
                dead(false);
                break;

            case 24: // Tome (Magical Amulet) / Crown / Grail / Fountain of Youth
            {
                if (sk()) { super_kroz_goal_item(xway, yway); break; }
                if (level_set_is("caverns") && Level == 31) {   // CAVERNS5.INC: a decoy
                    go(xway, yway, human);
                    flash(8, 25, "The illusion vanishes before your eyes, Adventurer!");
                    break;
                }
                const int gx = PX + xway, gy = PY + yway;      // the original hardcodes these
                const bool five = level_set_is("caverns") || level_set_is("dungeons");
                tome_message();
                for (int i = 0; i < (five ? 5 : 3); i++) tome_effects();
                for (int x = 1; x <= 24; x++) for (int y = 5; y >= 1; y--) {
                    sound(x*45+y*10); delay_ms(y*3); nosound(); delay_ms(40);
                    draw_cell(gx, gy, CH_TOME, rand()%16, rand()%16);
                    renderer_present();
                }
                draw_cell(gx, gy, CH_STAIRS, 16, 2);
                PF[gx][gy] = TILE_STAIRS;
                Score += 5000; update_info(); clear_keys();
                if (level_set_is("caverns"))
                    flash(4, 25, "The Priceless Amulet of Kroz is finally yours--50,000 points!");
                else if (level_set_is("dungeons"))
                    flash(5, 25, "The Magical Staff of Kroz is finally yours--50,000 points!");
                else if (level_set_is("lost") || level_set_is("lost_demo"))
                    flash(6, 25, "The Sacred Tome of Kroz is finally yours--50,000 points!");
                else
                    flash(5, 25, "The Magical Amulet of Kroz is finally yours--50,000 points!");
                flash(9, 25, "Congratualtions, Adventurer, you finally did it!!!");
                break;
            }

            case 25: // Tunnel
            {
                PXOld = PX; PYOld = PY;
                go(xway, yway, human);
                delay_ms(350); foot_step(); delay_ms(500); foot_step();
                PF[PX][PY] = TILE_TUNNEL;
                draw_cell(PX, PY, CH_TUNNEL, 15, 0);
                // Find another tunnel
                int tx = PX, ty = PY;
                int tries = 0;
                while (tries < 1000) {
                    int cx = rand() % X_SIZE + X_BOT;
                    int cy = rand() % Y_SIZE + Y_BOT;
                    if (PF[cx][cy] == TILE_TUNNEL && !(cx == PXOld+xway && cy == PYOld+yway)) {
                        tx = cx; ty = cy; break;
                    }
                    tries++;
                }
                // Try to find empty adjacent cell
                bool found_exit = false;
                for (int i = 0; i < 100 && !found_exit; i++) {
                    int a2 = rand() % 3 - 1, b2 = rand() % 3 - 1;
                    int nx = tx + a2, ny = ty + b2;
                    if (nx >= X_BOT && nx <= X_TOP && ny >= Y_BOT && ny <= Y_TOP) {
                        int t2 = PF[nx][ny];
                        if (t2 == 0 || t2 == 32 || t2 == 33 || t2 == 37 || t2 == 39 ||
                            (t2 >= 55 && t2 <= 57) || t2 == 67 || (t2 >= 224 && t2 <= 231)) {
                            tx = nx; ty = ny; found_exit = true;
                        }
                    }
                }
                nosound();
                PX = tx; PY = ty;
                int t3 = PF[PX][PY];
                Replacement = (t3 >= TILE_CWALL1 && t3 <= TILE_CWALL3) ? t3 :
                              (t3 == TILE_ROPE) ? TILE_ROPE : 0;
                PF[PX][PY] = TILE_PLAYER;
                for (int i = 0; i < 40; i++) draw_cell(PX, PY, CH_PLAYER, rand()%16, rand()%8);
                nosound();
                if (T[5] < 1) draw_cell(PX, PY, CH_PLAYER, 14, 0);
                else          draw_cell(PX, PY, ' ', 0, 0);
                clear_keys();
                if (!found_has(g_FoundSet, 25)) {
                    found_add(g_FoundSet, 25);
                    flash(16, 25, "You passed through a secret Tunnel!");
                }
                break;
            }

            case 26: // Freeze
                go(xway, yway, human);
                add_score(11); grab_sound();
                delay_ms(200);
                T[7] = 55;
                if (!found_has(g_FoundSet, 26)) {
                    found_add(g_FoundSet, 26);
                    if (sk_time_names())  flash(15, 25, "You have activated a Freeze Time spell!");
                    else                  flash(13, 25, "You have activated a Freeze Creature spell!");
                }
                break;

            case 27: // Nugget
                go(xway, yway, human);
                add_score(27); grab_sound();
                if (!found_has(g_FoundSet, 27)) {
                    found_add(g_FoundSet, 27);
                    flash(15, 25, "You found a Gold Nugget...500 points!");
                }
                break;

            case 28: // Quake
            {
                go(xway, yway, human);
                delay_ms(400);
                for (int i = 0; i < 50; i++) {
                    bool placed_rock = false;
                    for (int tries = 0; tries < 200 && !placed_rock; tries++) {
                        int qx = rand() % X_SIZE + X_BOT;
                        int qy = rand() % Y_SIZE + Y_BOT;
                        int t2 = PF[qx][qy];
                        if (t2 == 0 || (t2 >= 1 && t2 <= 3) || t2 == 5 ||
                            (t2 >= 7 && t2 <= 11) || t2 == 15 || t2 == 16 ||
                            t2 == 26 || t2 == 32 || t2 == 33 || t2 == 37 ||
                            t2 == 39 || t2 == 67 || (t2 >= 224 && t2 <= 231)) {
                            placed_rock = true;
                            if (level_set_is("return") || level_set_is("temple") || level_set_is("dungeons")) {
                                PF[qx][qy] = TILE_BLOCK;          // RETURN/TEMPLE.PAS, DUNGEON5.INC Quake
                                draw_cell(qx, qy, CH_BLOCK, 6, 0);
                            } else {
                                PF[qx][qy] = TILE_ROCK;
                                draw_cell(qx, qy, CH_ROCK, 7, 0);
                            }
                        }
                    }
                    delay_ms(8);
                }
                if (!found_has(g_FoundSet, 28)) {
                    found_add(g_FoundSet, 28);
                    clear_keys();
                    flash(15, 25, "Oh no, you set off an Earthquake trap!");
                }
                break;
            }

            case 29: // IBlock
                draw_cell(PX+xway, PY+yway, CH_BLOCK, 6, 0);
                PF[PX+xway][PY+yway] = TILE_BLOCK;
                block_sound(); clear_keys();
                if (!found_has(g_FoundSet, 29)) {
                    found_add(g_FoundSet, 29);
                    flash(13, 25, "An Invisible Crumbled Wall blocks your way.");
                }
                break;

            case 30: // IWall
                draw_cell(PX+xway, PY+yway, CH_WALL, 6, 0);
                PF[PX+xway][PY+yway] = TILE_WALL;
                block_sound(); clear_keys();
                if (!found_has(g_FoundSet, 30)) {
                    found_add(g_FoundSet, 30);
                    flash(17, 25, "An Invisible Wall blocks your way.");
                }
                break;

            case 31: // IDoor
                draw_cell(PX+xway, PY+yway, CH_DOOR, 3, 5);
                PF[PX+xway][PY+yway] = TILE_DOOR;
                block_sound(); clear_keys();
                if (!found_has(g_FoundSet, 31)) {
                    found_add(g_FoundSet, 31);
                    flash(17, 25, "An Invisible Door blocks your way.");
                }
                break;

            case 32: go(xway, yway, human); break; // Stop

            case 33: // Trap2
                go(xway, yway, human);
                for (int x = X_BOT; x <= X_TOP; x++)
                    for (int y = Y_BOT; y <= Y_TOP; y++)
                        if (PF[x][y] == 33) PF[x][y] = 0;
                break;

            case 34: // Zap
            {
                go(xway, yway, human);
                grab_sound();
                int killed = 0, tryc = 0;
                while (killed < 40 && tryc < 500) {
                    tryc++;
                    int which = rand() % 3;
                    if (which == 0 && SNum > 1) {
                        int i = rand() % SNum + 1;
                        if (SX[i] != 0) {
                            killed++;
                            for (int x = 80; x >= 3; x--) {
                                sound(x*5); draw_cell(SX[i],SY[i],(uint8_t)Slow_ch,rand()%16,0);
                            } nosound();
                            draw_cell(SX[i],SY[i],' ',0,0);
                            PF[SX[i]][SY[i]] = 0; SX[i] = 0;
                        }
                    } else if (which == 1 && MNum > 1) {
                        int i = rand() % MNum + 1;
                        if (MX[i] != 0) {
                            killed++;
                            for (int x = 80; x >= 3; x--) {
                                sound(x*5); draw_cell(MX[i],MY[i],(uint8_t)Medium_ch,rand()%16,0);
                            } nosound();
                            draw_cell(MX[i],MY[i],' ',0,0);
                            PF[MX[i]][MY[i]] = 0; MX[i] = 0;
                        }
                    } else if (which == 2 && FNum > 1) {
                        int i = rand() % FNum + 1;
                        if (FX[i] != 0) {
                            killed++;
                            for (int x = 80; x >= 3; x--) {
                                sound(x*5); draw_cell(FX[i],FY[i],(uint8_t)Fast_ch,rand()%16,0);
                            } nosound();
                            draw_cell(FX[i],FY[i],' ',0,0);
                            PF[FX[i]][FY[i]] = 0; FX[i] = 0;
                        }
                    }
                }
                clear_keys();
                Score += (killed / 3) + 2; update_info();
                if (!found_has(g_FoundSet, 34)) {
                    clear_keys(); flash(25, 25, "A Creature Zap Spell!");
                    found_add(g_FoundSet, 34);
                }
                break;
            }

            case 35: // Create
                if (!Sideways) {
                    go(xway, yway, human);
                    if (SNum < 945) {
                        for (int i = 0; i < 45; i++) {
                            bool placed_slow = false;
                            for (int tries = 0; tries < 120 && !placed_slow; tries++) {
                                int cx = rand() % X_SIZE + X_BOT;
                                int cy = rand() % Y_SIZE + Y_BOT;
                                if (PF[cx][cy] == 0 || PF[cx][cy] == 224) {
                                    placed_slow = true; PF[cx][cy] = TILE_SLOW;
                                    draw_cell(cx, cy, (uint8_t)Slow_ch, 12, 0);
                                    SNum++; SX[SNum] = (uint8_t)cx; SY[SNum] = (uint8_t)cy;
                                    delay_ms(5);
                                }
                            }
                        }
                    }
                    add_score(35); clear_keys();
                    if (!found_has(g_FoundSet, 35)) {
                        flash(21, 25, "A Creature Creation Trap!"); found_add(g_FoundSet, 35);
                    }
                } else {
                    if (Gems > 13) {
                        go(xway, yway, human); Gems -= 3; update_info();
                        if (rand() % 2 == 0)
                            flash(12, 25, "A strong wind blows away three of your Gems!");
                        else
                            flash(11, 25, "Three of your Gems dissolve before your eyes!");
                    } else {
                        flash(4, 25, "You find nothing here!");
                    }
                }
                break;

            case 36: // Generator
                if (human) {
                    block_sound();
                    if (!found_has(g_FoundSet, 36)) {
                        flash(14, 25, "You have discovered a Creature Generator!");
                        found_add(g_FoundSet, 36);
                    }
                }
                break;

            case 37: // Trap3
                go(xway, yway, human);
                for (int x = X_BOT; x <= X_TOP; x++)
                    for (int y = Y_BOT; y <= Y_TOP; y++)
                        if (PF[x][y] == 37) PF[x][y] = 0;
                break;

            case 38: // MBlock
                if (human) {
                    block_sound(); add_score(4); clear_keys();
                    if (!found_has(g_FoundSet, 38)) {
                        found_add(g_FoundSet, 38);
                        flash(19, 25, "A Moving Wall blocks your way.");
                    }
                }
                break;

            case 39: // Trap4
                go(xway, yway, human);
                for (int x = X_BOT; x <= X_TOP; x++)
                    for (int y = Y_BOT; y <= Y_TOP; y++)
                        if (PF[x][y] == 39) PF[x][y] = 0;
                break;

            case 41: // ShowGems
            {
                go(xway, yway, human);
                grab_sound();
                delay_ms(200);
                for (int i = 0; i < Difficulty*2+5; i++) {
                    bool placed_gem = false;
                    for (int tries = 0; tries < 100 && !placed_gem; tries++) {
                        int cx = rand() % X_SIZE + X_BOT;
                        int cy = rand() % Y_SIZE + Y_BOT;
                        if (PF[cx][cy] == 0) {
                            placed_gem = true; PF[cx][cy] = TILE_GEM;
                            draw_cell(cx, cy, CH_GEM, (uint8_t)GemColor, 0);
                            delay_ms(50);
                        }
                    }
                }
                clear_keys();
                flash(11, 25, "Yah Hoo! You discovered a Reveal Gems Scroll!");
                break;
            }

            case 42: // Tablet
                go(xway, yway, human);
                grab_sound();
                if (level_set_is_super_kroz()) {
                    // RETURN.PAS / TEMPLE.PAS / CRUSADE.PAS: smaller bonus, other text
                    Score += Level + 100; update_info();
                    if (!found_has(g_FoundSet, 42)) {
                        found_add(g_FoundSet, 42);
                        flash(4, 25, "You found an ancient Tablet with writing on it...huge points!");
                    }
                } else {
                    Score += Level + 250; update_info();
                    if (!found_has(g_FoundSet, 42)) {
                        found_add(g_FoundSet, 42);
                        flash(7, 25, "You found an Ancient Tablet of Wisdom...2,500 points!");
                    }
                }
                clear_keys();
                tablet_message(Level);
                break;

            case 44: // BlockSpell
            {
                go(xway, yway, human);
                for (int x = X_BOT; x <= X_TOP; x++)
                    for (int y = Y_BOT; y <= Y_TOP; y++)
                        if (PF[x][y] == TILE_ZBLOCK) {
                            sound(200); PF[x][y] = 0;
                            for (int i = 0; i < 20; i++) draw_cell(x, y, CH_BLOCK, rand()%16, 0);
                            draw_cell(x, y, ' ', 0, 0); nosound();
                        }
                if (!level_set_is("return"))       // Return leaves other BlockSpells
                    for (int x = X_BOT; x <= X_TOP; x++)
                        for (int y = Y_BOT; y <= Y_TOP; y++)
                            if (PF[x][y] == 44) PF[x][y] = 0;
                clear_keys();
                if (level_set_is("return")) {
                    flash(19, 25, "You've triggered a secret area.");
                } else if (sk()) {
                    flash(20, 25, "You've triggered Exploding Walls!");
                } else if (!found_has(g_FoundSet, 44)) {
                    found_add(g_FoundSet, 44);
                    flash(19, 25, "You triggered Exploding Walls!");
                } else clear_keys();
                break;
            }

            case 45: // Chance pouch
            {
                int a2 = sk() ? 25 : rand() % Difficulty + 13;   // Super Kroz: always 25
                go(xway, yway, human);
                grab_sound();
                Score += 100; Gems += a2; update_info(); clear_keys();
                char buf[64];
                snprintf(buf, sizeof(buf), "You found a Pouch containing %d Gems!", a2);
                flash(15, 25, buf);
                restore_border();
                break;
            }

            case 46: // Statue
                if (human) {
                    block_sound(); clear_keys();
                    flash(9, 25, "Statues are very dangerous...they drain your Gems!");
                }
                break;

            case 47: // WallVanish
            {
                go(xway, yway, human);
                for (int i = 0; i < 75; i++) {
                    bool found_wall = false;
                    for (int tries = 0; tries < 200 && !found_wall; tries++) {
                        int qx = rand() % X_SIZE + X_BOT;
                        int qy = rand() % Y_SIZE + Y_BOT;
                        if (PF[qx][qy] == TILE_BLOCK || PF[qx][qy] == TILE_WALL) {
                            found_wall = true;
                            draw_cell(qx, qy, ' ', 0, 0);
                            PF[qx][qy] = (PF[qx][qy] == TILE_BLOCK) ? 29 : 30;
                        }
                    }
                }
                clear_keys();
                flash(4, 25, "Yikes!  A trap has made many of the wall sections invisible!");
                break;
            }

            case 48: go(xway, yway, human); grab_sound(); if (Bonus == 0) Bonus = 1; break;
            case 49: go(xway, yway, human); grab_sound(); if (Bonus == 1) Bonus = 2; break;
            case 50: go(xway, yway, human); grab_sound(); if (Bonus == 2) Bonus = 3; break;
            case 51: // KROZ bonus
                go(xway, yway, human); grab_sound();
                if (Bonus == 3) {
                    clear_keys();
                    delay_ms(200);
                    Score += 1000; update_info();
                    flash(17, 25, "Super Kroz Bonus -- 10,000 points!");
                }
                break;

            case 52: case 53: case 54: // OWalls
                if (human) {
                    block_sound(); add_score(14); clear_keys();
                    if (!found_has(g_FoundSet, 14)) {
                        found_add(g_FoundSet, 14);
                        flash(20, 25, "A Solid Wall blocks your way.");
                    }
                }
                break;

            case 55: case 56: case 57: // CWalls (passable)
                go(xway, yway, human);
                break;

            case 58: case 59: case 60: // OSpells (open walls)
            {
                int original = spot;
                int wall_id = (original == 58) ? 52 : (original == 59) ? 53 : 54;
                go(xway, yway, human);
                for (int x = X_BOT; x <= X_TOP; x++)
                    for (int y = Y_BOT; y <= Y_TOP; y++)
                        if (PF[x][y] == (uint8_t)wall_id) {
                            PF[x][y] = 0;
                            for (int i = 0; i < 30; i++) draw_cell(x,y,(uint8_t)(220+rand()%4),rand()%15,0);
                            draw_cell(x,y,' ',0,0); delay_ms(8);
                        }
                for (int x = X_BOT; x <= X_TOP; x++)
                    for (int y = Y_BOT; y <= Y_TOP; y++)
                        if (PF[x][y] == (uint8_t)original) { PF[x][y] = 0; draw_cell(x,y,' ',0,0); }
                clear_keys();
                if (sk()) {
                    flash(level_set_is("crusade") ? 14 : 16, 25, "Magic has been released is this chamber!");
                } else if (!found_has(g_FoundSet, original)) {
                    found_add(g_FoundSet, original);
                    flash(14, 25, "Magic has been released is this chamber!");
                }
                break;
            }

            case 61: case 62: case 63: // CSpells (close walls)
            {
                int original = spot;
                int cwall_id = (original == 61) ? 55 : (original == 62) ? 56 : 57;
                go(xway, yway, human);
                for (int x = X_BOT; x <= X_TOP; x++)
                    for (int y = Y_BOT; y <= Y_TOP; y++)
                        if (PF[x][y] == (uint8_t)cwall_id) {
                            PF[x][y] = TILE_WALL;
                            for (int i = 0; i < 30; i++) draw_cell(x,y,(uint8_t)(220+rand()%4),rand()%15,0);
                            draw_cell(x,y,CH_WALL,6,0); delay_ms(8);
                        }
                for (int x = X_BOT; x <= X_TOP; x++)
                    for (int y = Y_BOT; y <= Y_TOP; y++)
                        if (PF[x][y] == (uint8_t)original) { PF[x][y] = 0; draw_cell(x,y,' ',0,0); }
                clear_keys();
                if (sk()) {
                    flash(14, 25, "Oh no, new Walls have magically appeared!");
                } else if (!found_has(g_FoundSet, original)) {
                    found_add(g_FoundSet, original);
                    flash(18, 25, "New Walls have magically appeared!");
                }
                break;
            }

            case 65: // Rock
                if (human) {
                    int rxway = 0, ryway = 0;
                    bool nogo = false;
                    if (xway ==  1) rxway =  2;
                    if (xway == -1) rxway = -2;
                    if (yway ==  1) ryway =  2;
                    if (yway == -1) ryway = -2;
                    RX = PX + rxway; RY = PY + ryway;
                    if (xway ==  1 && RX > 65) nogo = true;
                    if (xway == -1 && RX < 2)  nogo = true;
                    if (yway ==  1 && RY > 24) nogo = true;
                    if (yway == -1 && RY < 2)  nogo = true;
                    clear_keys();
                    if (!nogo) {
                        int dest = PF[RX][RY];
                        if (dest == 0 || dest == 32 || dest == 33 || dest == 37 || dest == 39 ||
                            dest == 41 || dest == 44 || dest == 47 || (dest >= 55 && dest <= 57) ||
                            (dest >= 61 && dest <= 63) || dest == 67 || (dest >= 68 && dest <= 74) ||
                            (dest >= 224 && dest <= 231)) {
                            if (Replacement != TILE_ROPE || (Replacement == TILE_ROPE && yway == 0))
                                move_rock(xway, yway);
                            else block_sound();
                        } else if (dest >= 1 && dest <= 3) {
                            Score += PF[RX][RY]; move_rock(xway, yway);
                            sound(600); delay_ms(20); nosound();
                        } else if (dest == 4 || dest == 13 || dest == 14 || dest == 17 ||
                                   dest == 19 || dest == 20 || dest == 22 || dest == 24 ||
                                   dest == 25 || (dest >= 29 && dest <= 31) || dest == 36 ||
                                   dest == 38 || dest == 43 || dest == 46 || (dest >= 52 && dest <= 54) ||
                                   dest == 64 || dest == 65 || dest == 75) {
                            block_sound();
                        } else if (dest == 5 || (dest >= 7 && dest <= 12) || dest == 16 || dest == 18 ||
                                   dest == 21 || dest == 26 || dest == 27 || dest == 34 || dest == 35 ||
                                   dest == 42 || dest == 45 || (dest >= 48 && dest <= 51) ||
                                   (dest >= 58 && dest <= 60) || (dest >= 76 && dest <= 80) ||
                                   dest == 82 || dest == 83) {
                            move_rock(xway, yway); grab_sound();
                        } else if (dest == 66) {
                            move_rock(xway, yway); PF[RX][RY] = 0;
                            draw_cell(RX, RY, ' ', 0, 0);
                            if (!found_has(g_FoundSet, 0)) {
                                found_add(g_FoundSet, 0); clear_keys();
                                flash(21, 25, "The Boulder is vaporized!");
                            }
                        } else if (dest == 6 || dest == 23) {
                            delay_ms(80); nosound();
                            draw_cell(PX+xway, PY+yway, ' ', 0, 0);
                            go(xway, yway, human);
                            delay_ms(200);
                        } else {
                            block_sound();
                        }
                    } else {
                        block_sound();
                    }
                    if (!found_has(g_FoundSet, 65)) {
                        found_add(g_FoundSet, 65); clear_keys();
                        flash(21, 25, "You pushed a big Boulder!");
                    }
                }
                break;

            case 66: // EWall
                if (human) {
                    Gems--;
                    if (Gems < 0) dead(true);
                    add_score(20); static_sound();
                    if (!found_has(g_FoundSet, 66)) {
                        found_add(g_FoundSet, 66); clear_keys();
                        flash(11, 25, "You hit a Electrified Wall!  You lose one Gem.");
                    } else clear_keys();
                }
                break;

            case 67: case 224: case 225: case 226: case 227:
            case 228: case 229: case 230: case 231: // Trap5-13
            {
                int a2 = PF[PX+xway][PY+yway];
                go(xway, yway, human);
                for (int x = X_BOT; x <= X_TOP; x++)
                    for (int y = Y_BOT; y <= Y_TOP; y++)
                        if (PF[x][y] == (uint8_t)a2) PF[x][y] = 0;
                break;
            }

            case 68: case 69: case 70: case 71: case 72: case 73: case 74: // Triggers
            {
                int a2 = PF[PX+xway][PY+yway];
                go(xway, yway, human);
                int ti;
                uint8_t tch;
                switch (a2) {
                    case 68: ti = 4;  tch = CH_BLOCK;      break;
                    case 69: ti = 65; tch = CH_ROCK;       break;
                    case 70: ti = 9;  tch = CH_GEM;        break;
                    case 71: ti = 10; tch = CH_INVISIBLE;  break;
                    case 72: ti = 5;  tch = CH_WHIP;       break;
                    case 73: ti = 27; tch = CH_NUGGET;     break;
                    case 74: ti = 20; tch = CH_TREE;       break;
                    default: ti = 0;  tch = 0;              break;
                }
                for (int b = 0; b < 10; b++) {
                    sound((b + 25) * b * 2);
                    trigger_trap(false, ti, tch);
                    delay_ms(5);
                }
                nosound();
                trigger_trap(true, ti, tch);
                clear_keys();
                break;
            }

            case 75: // Rope
                if (human) {
                    OneMove = true;
                    go(xway, yway, human);
                    if (!found_has(g_FoundSet, 75)) {
                        found_add(g_FoundSet, 75); clear_keys();
                        flash(24, 25, "You grabbed a Rope.");
                    }
                }
                break;

            case 76: case 77: case 78: case 79: case 80: // DropRope
            {
                int a2 = PF[PX+xway][PY+yway];
                if (human) OneMove = true;
                go(xway, yway, human);
                for (int x = X_BOT; x <= X_TOP; x++)
                    for (int y = Y_BOT; y <= Y_TOP; y++)
                        if (PF[x][y] == (uint8_t)a2) {
                            int ri = y;
                            while (ri <= 23) {
                                if (PF[x][ri] == TILE_PLAYER) Replacement = TILE_ROPE;
                                else PF[x][ri] = TILE_ROPE;
                                if (PF[x][ri] != TILE_ROPE)
                                    draw_cell(x, ri, CH_PLAYER, 14, 0);
                                else
                                    draw_cell(x, ri, CH_ROPE, 7, 0);
                                ri++;
                                if (ri > 23) break;
                                int n = PF[x][ri+1];
                                if (n == 4 || n == 13 || n == 14 || n == 17 ||
                                    (n >= 19 && n <= 25) || (n >= 29 && n <= 31) || n == 42 ||
                                    n == 43 || (n >= 52 && n <= 60) || (n >= 64 && n <= 66) ||
                                    n == 75 || (n >= 100 && n <= 223) || (n >= 232 && n <= 254))
                                    break;
                            }
                        }
                break;
            }

            case 252: // Secret message
                // Port: Secret_Message (tree secret)
                delay_ms(300);
                clear_keys();
                flash(4, 25, "You notice a secret message carved into the old tree...");
                flash(14, 25, "\"Goodness of Heart Overcomes Adversity.\"");
                break;

            case 81: // Amulet of Yendor (Lost Adventures L26) — LOST1.LEV Got_Amulet
                if (level_set_is("lost") || level_set_is("lost_demo")) {
                    go(xway, yway, human);
                    grab_sound();
                    for (int x = 45; x >= 11; x--)
                        for (int y = 13; y >= 1; y--) { sound(x * x * y); delay_ms(y + 1); }
                    nosound();
                    Score += 2500;
                    update_info();
                    flash(7, 25, "You have found the Amulet of Yendor -- 25,000 points!");
                    flash(5, 25, "(It seems that Kroz and Rogue share the same underground!)");
                    flash(5, 25, "Your quest for the treasure of Kroz must still continue...");
                } else if (human) {
                    block_sound();
                }
                break;

            case 82: shoot_right(xway, yway, human); break;
            case 83: shoot_left(xway, yway, human);  break;

            default:
                if (human) block_sound();
                break;
        }
    }

    JUMP_END:
    OneMove = false;
}

// ─── player_move ─────────────────────────────────────────────────────────────
// Process one player input event. Port of KINGDOM.PAS Player_Move.
void player_move() {
    uint8_t k = get_key();
    switch (k) {
        case KEY_NONE: break;

        case KEY_PAUSE:
            play(500,500,100); play(200,100,2);
            clear_keys();
            flash(18, 25, " Press any key to resume game. ");
            restore_border();
            break;

        case KEY_QUIT:
            play(600,600,100); play(450,450,100); play(300,300,100); play(99,99,99);
            clear_keys();
            flash(15, 25, " Are you sure you want to quit (Y/N)? ");
            {
                uint8_t ch = get_key();
                // 'y' (121) added to key map; also accept KEY_QUIT (Q again) as yes.
                if (ch == 'y' || ch == 'Y' || ch == KEY_QUIT) sign_off();
                else restore_border();
            }
            break;

        case KEY_TELEPORT:
            if (Teleports < 1) { none_sound(); break; }
            Teleports--;
            update_info();
            for (int i = 0; i < 25; i++) draw_cell(PX, PY, CH_PLAYER, rand()%16, rand()%8);
            if (Replacement == TILE_ROPE) draw_cell(PX, PY, CH_ROPE, 7, 0);
            else draw_cell(PX, PY, ' ', 0, 0);
            PF[PX][PY] = Replacement;
            sound(20); PX = 0;
            while (PX == 0) {
                int x = rand() % X_SIZE + X_BOT;
                int y = rand() % Y_SIZE + Y_BOT;
                // Only empty squares (KINGDOM.PAS: if PF[x,y] = Null), so a
                // teleport never lands on (and erases) a hidden trap or wall.
                if (PF[x][y] == TILE_NULL)
                    { PX = x; PY = y; PF[PX][PY] = TILE_PLAYER; }
            }
            nosound(); Replacement = 0; clear_keys();
            for (int i = 0; i < 50; i++) draw_cell(PX, PY, CH_PLAYER, rand()%16, rand()%8);
            if (T[5] < 1) draw_cell(PX, PY, CH_PLAYER, 14, 0);
            else          draw_cell(PX, PY, ' ', 0, 0);
            break;

        case KEY_WHIP:
            if (Whips < 1) { none_sound(); break; }
            Whips--;
            sound(70);
            if (PY > Y_BOT && PX > X_BOT) hit(PX-1, PY-1, '\\');
            if (PX > X_BOT)               hit(PX-1, PY,   (uint8_t)196);
            if (PY < Y_TOP && PX > X_BOT) hit(PX-1, PY+1, '/');
            if (PY < Y_TOP)               hit(PX,   PY+1, (uint8_t)196);
            if (PY < Y_TOP && PX < X_TOP) hit(PX+1, PY+1, '\\');
            if (PX < X_TOP)               hit(PX+1, PY,   (uint8_t)196);
            if (PY > Y_BOT && PX < X_TOP) hit(PX+1, PY-1, '/');
            if (PY > Y_BOT)               hit(PX,   PY-1, (uint8_t)196);
            nosound();
            update_info(); clear_keys();
            break;

        case KEY_N:  game_move( 0,-1, P_MOVE); break;
        case KEY_S:  game_move( 0, 1, P_MOVE); break;
        case KEY_E:  game_move( 1, 0, P_MOVE); break;
        case KEY_W:  game_move(-1, 0, P_MOVE); break;
        case KEY_NW: game_move(-1,-1, P_MOVE); break;
        case KEY_NE: game_move( 1,-1, P_MOVE); break;
        case KEY_SW: game_move(-1, 1, P_MOVE); break;
        case KEY_SE: game_move( 1, 1, P_MOVE); break;

        case KEY_SHOW_FOUND:  g_FoundSet.reset(); break; // clear — show all messages again
        case KEY_HIDE_FOUND:  g_FoundSet.set();   break; // fill  — suppress all messages

        // Cheats work in secret mode only (KINGDOM4.INC GetKey: if Difficulty=9).
        case KEY_CHEAT_STAIRS:
            if (Difficulty != 9) break;
            if (PX + 1 <= X_TOP) { PF[PX+1][PY] = TILE_STAIRS; draw_cell(PX+1, PY, CH_STAIRS, 15, 7); }
            sound(2000); delay_ms(40); nosound();
            break;
        case KEY_CHEAT_MAX:
            if (Difficulty != 9) break;
            Gems = 150; Whips = 99; Teleports = 99; Keys = 9; update_info();
            break;

        case KEY_SAVE:    save_game();    break;
        case KEY_RESTORE: restore_game(); break;

        default: break;
    }
}
