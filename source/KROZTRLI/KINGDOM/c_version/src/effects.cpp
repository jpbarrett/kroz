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



// effects.cpp — scoring, death, special tile effects, level transition
#include "effects.hpp"
#include "globals.hpp"
#include "types.hpp"
#include "renderer.hpp"
#include "ui.hpp"
#include "audio.hpp"
#include "input.hpp"
#include "playfield.hpp"
#include "levels.hpp"
#include <cstdlib>
#include <cstring>

// Forward declarations (player.hpp not included to avoid circular deps)
void border();

// ─── add_score ────────────────────────────────────────────────────────────────
// Port of KINGDOM1.INC AddScore.
void add_score(int what) {
    switch (what) {
        case 1: case 2: case 3:  Score += what;                          break;
        case 4: case 14: if (Score > 2) Score -= 2;                      break;
        case 5:  Score += 1;                                              break;
        case 6:  Score += Level;                                          break;
        case 7:  Score += 5;                                              break;
        case 9:  Score += 1;                                              break;
        case 10: Score += 10;                                             break;
        case 11: Score += 1;                                              break;
        case 15: Score += 2;                                              break;
        case 16: if (Score > 5) Score -= 5;                              break;
        case 20: if (Score > Level) Score -= Level / 2;                  break;
        case 22: Score += 25;                                             break;
        case 27: Score += 50;                                             break;
        case 35: Score += Level * 2;                                      break;
        case 36: Score += 50;                                             break;
        case 38: Score += 1;                                              break;
        default: break;
    }
    update_info();
}

// ─── dead ─────────────────────────────────────────────────────────────────────
// Port of KINGDOM1.INC Dead.
void dead(bool dead_dot)
{
    // if(dead_dot) //invicibility mode!!!!!!!!!!!!!!!!!!!!!!!!!!
    // {
    //     Gems = 1000;
    //     return;
    // }

    if (Gems > 9) {
        ui_print_num(8, Gems);
    } else {
        Gems = 0;
        // Display gems in warning color
        draw_string(70, 8, "     ", 0, 7);
        draw_string(73, 8, "0", 4, 7);
    }

    if (dead_dot) {
        // Flash player with random colors
        for (int i = 0; i < 60; i++) {
            draw_cell(PX, PY, CH_PLAYER, rand() % 16, rand() % 8);
            sound((60 - i) * (60 - i));
            if (i % 5 == 0) renderer_present();
        }
        nosound();
    }

    clear_keys();
    // "YOU HAVE DIED!!" in title row
    draw_fill_rect(1, 1, 68, 1, 7);
    draw_string(27, 1, "YOU HAVE DIED!!", 16, 7);
    renderer_present();

    bool shown = false;
    while (!keypressed()) {
        uint8_t c = (shown ? 14 : 15);
        if (dead_dot)
            draw_cell(PX, PY, '*', c, 0);
        draw_string(21, 25, "Press any key to continue.", c, 0);
        renderer_present();
        shown = !shown;
        delay_ms(120);
    }
    clear_keys();

    Restart = true;
}

// ─── tome_message ─────────────────────────────────────────────────────────────
void tome_message() {
    flash(6, 25, " You reach out to grab the object of your long quest... ");
    flash(19, 25, " the Magical Amulet of Kroz. ");
    flash(7, 25, " Your body surges with electricity as you clutch it! ");
}

// ─── tome_effects ─────────────────────────────────────────────────────────────
// Port of KINGDOM4.INC Tome_Effects.
void tome_effects() {
    for (int b = 7; b >= 0; b--) {
        for (int x = X_BOT; x <= X_TOP; x++) {
            for (int y = Y_BOT; y <= Y_TOP; y++) {
                if (PF[x][y] == 0) {
                    sound(x * y * (b + 1));
                    uint8_t fg = (uint8_t)(b * 2);
                    uint8_t bg = (b % 2) ? 7 : 0;
                    draw_cell(x, y, CH_WALL, fg, bg);
                }
            }
        }
        renderer_present();
        delay_ms(40);
    }
    nosound();
}

// ─── tablet_message ──────────────────────────────────────────────────────────
// Port of KINGDOM5.INC Tablet_Message.
void tablet_message(int level) {
    switch (level) {
        case 1:
            flash(5, 25, "Once again you uncover the hidden tunnel leading to Kroz!");
            break;
        case 2:
            flash(7, 25, "Warning to all Adventurers:  No one returns from Kroz!");
            break;
        case 4:
            flash(8, 25, "Adventurer, try the top right corner if you desire.");
            break;
        case 6:
            flash(6, 25, "A strange magical gravity force is tugging you downward!");
            break;
        case 8:
        case 24:
            flash(12, 25, "You have choosen the greedy path Adventurer!");
            break;
        case 9:
            flash(3, 25, "A magical forest grows out of control in this region of Kroz!");
            break;
        case 10:
            flash(9, 25, "Sometimes, Adventurer, Gems can be crystal clear.");
            break;
        case 12:
            flash(11, 25, "The lava will block a slow Adventurer's path!");
            break;
        case 14:
            flash(9, 25, "Follow the sequence if you wish to be successful.");
            break;
        case 18: {
            flash(4, 25, "\"Barriers of water, like barriers in life, can always be...\"");
            for (int x = X_BOT; x <= X_TOP; x++) {
                for (int y = Y_BOT; y <= Y_TOP; y++) {
                    if (PF[x][y] == TILE_RIVER) {
                        sound(x * y);
                        PF[x][y] = TILE_ZBLOCK;
                        draw_cell(x, y, CH_BLOCK, 6, 0);
                        delay_ms(4);
                    }
                }
            }
            nosound();
            renderer_present();
            flash(26, 25, "\"...Overcome!\"");
            break;
        }
        case 20:
            flash(16, 25, "These walls will seek to entrap you!");
            break;
        case 22: {
            flash(6, 25, "\"If goodness is in my heart, that which flows shall...\"");
            for (int x = X_BOT; x <= X_TOP; x++) {
                for (int y = Y_BOT; y <= Y_TOP; y++) {
                    if (PF[x][y] == TILE_RIVER) {
                        sound(x * y);
                        PF[x][y] = TILE_NUGGET;
                        draw_cell(x, y, CH_NUGGET, 14, 0);
                        delay_ms(1);
                    }
                }
            }
            nosound();
            renderer_present();
            flash(25, 25, "\"...Turn to Gold!\"");
            break;
        }
        default:
            break;
    }
}

// ─── end_routine ─────────────────────────────────────────────────────────────
// Port of KINGDOM1.INC End_Routine (Level 25 completion).
void end_routine() {
    foot_step(); delay_ms(300);
    foot_step(); delay_ms(300);
    foot_step();

    // Flashing animation
    for (int i = 0; i < 80; i++) {
        draw_cell(PX, PY, (uint8_t)(220 + rand() % 4), 14, 0);
        sound(i * 3);
        renderer_present();
        delay_ms(4);
    }
    nosound();

    draw_cell(PX, PY, CH_STAIRS, 16, 2);
    restore_border();
    flash(14, 25, "You are magically transported from Kroz!");
    clear_keys();

    draw_string(15, 25, "Your Gems are worth 100 points each...", 15, 0);
    renderer_present();
    for (int i = 1; i <= Gems; i++) {
        if (keypressed()) { Score += (Gems - i + 1) * 10; update_info(); break; }
        sound(i * 8 + 100); Score += 10; update_info(); delay_ms(20);
    }
    nosound();
    clear_keys();
    while (!keypressed()) delay_ms(10);
    clear_keys();

    restore_border();
    draw_string(15, 25, "Your Whips are worth 100 points each...", 15, 0);
    renderer_present();
    for (int i = 1; i <= Whips; i++) {
        if (keypressed()) { Score += (Whips - i + 1) * 10; update_info(); break; }
        sound(i * 10 + 200); Score += 10; update_info(); delay_ms(20);
    }
    nosound();
    clear_keys();
    while (!keypressed()) delay_ms(10);
    clear_keys();

    Restart = true;
}

// ─── level_transition ─────────────────────────────────────────────────────────
// Expanding-rectangle wipe from center, load new level, display it.
// Called after stairs are stepped on and Level has been incremented.
void level_transition() {
    foot_step();

    // Expanding clear from center of playfield
    for (int r = 0; r <= 30; r++) {
        int cx = 33, cy = 13;
        int x1 = cx - r;       if (x1 < X_BOT) x1 = X_BOT;
        int x2 = cx + r + 2;   if (x2 > X_TOP) x2 = X_TOP;
        int y1 = cy - r / 3;   if (y1 < Y_BOT) y1 = Y_BOT;
        int y2 = cy + r / 3 + 1; if (y2 > Y_TOP) y2 = Y_TOP;
        draw_fill_rect(x1, y1, x2, y2, GemColor);
        sound(r * 45);
        if (r % 5 == 0) renderer_present();
    }
    nosound();

    // Second pass: clear to black
    for (int r = 0; r <= 30; r++) {
        int cx = 33, cy = 13;
        int x1 = cx - r;       if (x1 < X_BOT) x1 = X_BOT;
        int x2 = cx + r + 2;   if (x2 > X_TOP) x2 = X_TOP;
        int y1 = cy - r / 3;   if (y1 < Y_BOT) y1 = Y_BOT;
        int y2 = cy + r / 3 + 1; if (y2 > Y_TOP) y2 = Y_TOP;
        draw_fill_rect(x1, y1, x2, y2, 0);
        sound(r * 45);
        if (r % 5 == 0) renderer_present();
    }
    nosound();

    // Clear entire playfield
    draw_fill_rect(X_BOT, Y_BOT, X_TOP, Y_TOP, 0);

    border();
    next_level();
    foot_step();
    display_playfield();
    foot_step();

    // Sparkle player entrance
    for (int i = 0; i < 60; i++) {
        draw_cell(PX, PY, CH_PLAYER, rand() % 16, rand() % 8);
        sound(i / 2);
        if (i % 8 == 0) renderer_present();
    }
    draw_cell(PX, PY, CH_PLAYER, 14, 0);
    nosound();
    renderer_present();
}

// ─── sign_off ─────────────────────────────────────────────────────────────────
void sign_off() {
    Restart = true;
    Done = true;
}
