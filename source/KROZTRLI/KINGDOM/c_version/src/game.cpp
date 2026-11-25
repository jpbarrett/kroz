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



// game.cpp — main game loop
// Port of KINGDOM.PAS BEGIN..END block (lines 629-830).
// Outer loop: NewGame (full reinit each death/restart).
// Inner loop: repeat Player_Move / AI-tick / random-events until Restart.
#include "game.hpp"
#include "player.hpp"
#include "creatures.hpp"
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
#include "title_screens.hpp"
#include <cstdlib>
#include <SDL2/SDL.h>

// AI tick rate: milliseconds between creature/random-event updates.
// Using ~50ms gives roughly 20 AI ticks/second, which approximates the
// original DOS timing on a standard 8-10 MHz machine.
static constexpr uint32_t AI_TICK_MS = 50;

// ─── run_game ─────────────────────────────────────────────────────────────────
void run_game() {
    while (!Done) {
        // ── New game (Pascal "NewGame: Title; ...") ─────────────────────────────
        // The title screen comes first every time, including after "play
        // another game", so difficulty and game (G) can be changed.
        title_logo();            // logo splash (Kroz trilogy, Lost Adventures)
        if (Done) break;
        title_screen();          // story + difficulty; sets the game (G); may set Done
        if (Done) break;
        title_menu();            // menu: instructions, story, ... ; hidden R = MixUp
        if (Done) break;
        define_levels();         // the chosen game's random-level object counts
        renderer_set_title(g_level_set->title);

        Restart = false;
        Level   = 1;
        init_screen();   // resets all state, draws HUD labels
        border();
        next_level();    // load level 1 into PF[][]

        draw_cell(PX, PY, CH_PLAYER, 14, 0);
        display_playfield();
        update_info();
        renderer_present();

        // Save initial values for the save/restore mechanic (S/R keys).
        I_Score      = Score;
        I_Gems       = Gems;
        I_Whips      = Whips;
        I_Teleports  = Teleports;
        I_Keys       = Keys;
        I_WhipPower  = WhipPower;
        I_Difficulty = Difficulty;
        I_PX         = PX;
        I_PY         = PY;
        I_FoundSet   = g_FoundSet;

        // Entrance sparkle animation (800 random-colour player frames + rising tone).
        clear_keys();
        for (int i = 1; i <= 800; i++) {
            draw_cell(PX, PY, CH_PLAYER,
                      (uint8_t)(rand() % 16), (uint8_t)(rand() % 8));
            sound(i / 2);
            if (i % 20 == 0) renderer_present();
        }
        draw_cell(PX, PY, CH_PLAYER, 14, 0);
        nosound();
        renderer_present();
        clear_keys();
        flash(17, 25, "Press any key to begin this level.");

        // ── Inner game loop ────────────────────────────────────────────────────
        uint32_t last_ai = SDL_GetTicks();

        while (!Restart && !Done) {
            // Process one player-input event (non-blocking; returns immediately
            // if no key is waiting).
            player_move();

            uint32_t now = SDL_GetTicks();
            if (now - last_ai >= AI_TICK_MS) {
                last_ai = now;

                // Decrement all status timers.
                for (int i = 1; i <= T_MAX; i++) T[i]--;

                // Creature moves (skip while Freeze active: T[7] >= 1 means frozen).
                if (T[7] < 1) {
                    if (T[1] < 1) move_slow();
                    if (T[2] < 1) move_medium();
                    if (T[3] < 1) move_fast();
                }
                if (T[8] < 1) move_mblock();

                // Statue gem drain (T[9] > 0 means a statue is active).
                if (T[9] > 0 && rand() % 18 == 0) {
                    Gems--;
                    if (Gems < 0) dead(true);
                    sound(3800); delay_ms(20); nosound();
                    ui_print_num(8, Gems);
                }

                // Redraw player (invisible when T[5] >= 1).
                if (T[5] < 1)
                    draw_cell(PX, PY, CH_PLAYER, 14, 0);

                // Refresh HUD numbers.
                update_info();

                // ── Generator: randomly spawn a slow creature ──────────────────
                if (GenNum > 0 && SNum < 995 && rand() % GenFactor == 0) {
                    bool spawned = false;
                    do {
                        int gx = rand() % X_SIZE + X_BOT;
                        int gy = rand() % Y_SIZE + Y_BOT;
                        if (PF[gx][gy] == TILE_NULL) {
                            spawned = true;
                            PF[gx][gy] = TILE_SLOW;
                            draw_cell(gx, gy, (uint8_t)Slow_ch, 15, 0);
                            SNum++;
                            SX[SNum] = (uint8_t)gx;
                            SY[SNum] = (uint8_t)gy;
                            for (int s = 5; s <= 70; s++) { sound(s * 8); delay_ms(1); }
                            nosound();
                        }
                    } while (!spawned && rand() % 50 != 0);
                }

                // ── Lava flow ──────────────────────────────────────────────────
                if (LavaFlow && rand() % 10 == 0) {
                    for (int i = 1; i <= LavaRate; i++) {
                        int lx = rand() % X_SIZE + X_BOT;
                        int ly = rand() % Y_SIZE + Y_BOT;
                        int lt = PF[lx][ly];
                        // Spreadable tile types (Pascal set literal).
                        bool ok = (lt == 0) ||
                                  (lt >= 1 && lt <= 4)   || lt == 5 ||
                                  (lt >= 7 && lt <= 11)  ||
                                  lt == 15 || lt == 16   ||
                                  (lt >= 18 && lt <= 21) ||
                                  (lt >= 26 && lt <= 28) ||
                                  (lt >= 32 && lt <= 35) ||
                                  (lt >= 37 && lt <= 39) ||
                                  lt == 41               ||
                                  (lt >= 42 && lt <= 44) ||
                                  lt == 45               ||
                                  (lt >= 47 && lt <= 51) ||
                                  lt == 57 || lt == 60 || lt == 64 ||
                                  (lt >= 67 && lt <= 74) ||
                                  (lt >= 77 && lt <= 83);
                        if (ok) {
                            bool adj = (lx + 1 <= X_TOP && PF[lx+1][ly] == TILE_LAVA) ||
                                       (lx - 1 >= X_BOT && PF[lx-1][ly] == TILE_LAVA) ||
                                       (ly + 1 <= Y_TOP && PF[lx][ly+1] == TILE_LAVA) ||
                                       (ly - 1 >= Y_BOT && PF[lx][ly-1] == TILE_LAVA);
                            if (adj) {
                                PF[lx][ly] = TILE_LAVA;
                                draw_cell(lx, ly, CH_LAVA, 12, 4);
                            }
                        }
                    }
                }

                // ── Gravity ────────────────────────────────────────────────────
                if (GravOn && Replacement != TILE_ROPE) {
                    GravCounter++;
                    if (GravCounter > GravRate) {
                        game_move(0, 1, G_MOVE);
                        GravCounter = 0;
                    }
                }

                // ── Magic EWalls: toggle CWall1 ↔ EWall ───────────────────────
                if (MagicEWalls && rand() % 8 == 0) {
                    for (int i = 1; i <= 100; i++) {
                        int ex = rand() % X_SIZE + X_BOT;
                        int ey = rand() % Y_SIZE + Y_BOT;
                        if (PF[ex][ey] == TILE_CWALL1) {
                            PF[ex][ey] = TILE_EWALL;
                            draw_cell(ex, ey, CH_EWALL, 12, 4);
                        }
                    }
                    for (int i = 1; i <= 100; i++) {
                        int ex = rand() % X_SIZE + X_BOT;
                        int ey = rand() % Y_SIZE + Y_BOT;
                        if (PF[ex][ey] == TILE_EWALL) {
                            PF[ex][ey] = TILE_CWALL1;
                            draw_cell(ex, ey, ' ', 0, 0);
                        }
                    }
                }

                // ── River evaporation ──────────────────────────────────────────
                if (EvapoRate > 0 && rand() % 10 == 0) {
                    for (int i = 1; i <= EvapoRate; i++) {
                        int rx = rand() % X_SIZE + X_BOT;
                        int ry = rand() % Y_SIZE + Y_BOT;
                        if (PF[rx][ry] == TILE_RIVER) {
                            draw_cell(rx, ry, ' ', 0, 0);
                            PF[rx][ry] = TILE_NULL;
                            for (int b = 0; b < 250; b++)
                                sound(rand() % (rx * 2 + 200) + rx);
                            nosound();
                        }
                    }
                }

                // ── Tree / Forest growth ───────────────────────────────────────
                if (TreeRate > 0 && rand() % 10 == 0) {
                    for (int i = 1; i <= TreeRate; i++) {
                        int tx = rand() % X_SIZE + X_BOT;
                        int ty = rand() % Y_SIZE + Y_BOT;
                        int tt = PF[tx][ty];
                        // Tiles that can be overgrown.
                        bool can_grow = (tt == 0  || tt == 16 || tt == 27 ||
                                         tt == 28 || tt == 32 || tt == 33 ||
                                         tt == 37 || tt == 39);
                        if (can_grow) {
                            auto near_tree = [&](int dx, int dy) {
                                int nx = tx + dx, ny = ty + dy;
                                if (nx < X_BOT || nx > X_TOP || ny < Y_BOT || ny > Y_TOP)
                                    return false;
                                return PF[nx][ny] == TILE_FOREST || PF[nx][ny] == TILE_TREE;
                            };
                            bool adj = near_tree(1,0) || near_tree(-1,0) ||
                                       near_tree(0,1) || near_tree(0,-1);
                            if (adj) {
                                if (rand() % 4 == 0) {
                                    PF[tx][ty] = TILE_TREE;
                                    draw_cell(tx, ty, CH_TREE, 6, 2);
                                } else {
                                    PF[tx][ty] = TILE_FOREST;
                                    draw_cell(tx, ty, CH_FOREST, 2, 0);
                                }
                            }
                        }
                    }
                }

                renderer_present();
            } else {
                SDL_Delay(4);  // yield CPU between frames
            }
        }
        // Restart = true → loop back to NewGame init.
    }
}
