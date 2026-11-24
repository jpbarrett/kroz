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
#include "level_select.hpp"
#include "player.hpp"
#include <SDL2/SDL.h>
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

// ─── Lost Adventures of Kroz tablets ─────────────────────────────────────────
// Sweep the playfield turning every `from` tile into `to` (to < 0: leave the
// tile unchanged and only redraw it), drawing `ch` in colour `fg` with a
// sound(x*y) tone, as the Pascal loops do.  Presents at most once per frame so
// the sweep is visible without vsync slowing it down.
static void sweep_tiles(int from, int to, uint8_t ch, uint8_t fg, int delay) {
    Uint32 last = SDL_GetTicks();
    for (int x = X_BOT; x <= X_TOP; x++) {
        for (int y = Y_BOT; y <= Y_TOP; y++) {
            if (PF[x][y] != from) continue;
            sound(x * y);
            if (to >= 0) PF[x][y] = (uint8_t)to;
            draw_cell(x, y, ch, fg, 0);
            if (delay > 0) delay_ms(delay);
            if (SDL_GetTicks() - last >= 16) { renderer_present(); last = SDL_GetTicks(); }
        }
    }
    nosound();
    renderer_present();
}

// Port of LOST5.MOV Prayer.
static void lost_prayer() {
    flash(8, 25, "On the Ancient Tablet is a short Mantra, a prayer...");
    flash(8, 25, "You take a deep breath and speak the words aloud...");
}

// Port of LOST5.MOV Tablet_Message (identical in the ADVKROZ build).
static void lost_tablet_message(int level) {
    switch (level) {
        case 1:  flash(5, 25, "Once again you uncover the hidden tunnel leading to Kroz!"); break;
        case 2:  flash(7, 25, "Warning to all Adventurers:  No one returns from Kroz!"); break;
        case 4:  flash(8, 25, "Adventurer, try the top right corner if you desire."); break;
        case 6:  flash(6, 25, "A strange magical gravity force is tugging you downward!"); break;
        case 8:  flash(10, 25, "Play this level as if viewing it from the side."); break;
        case 9:  flash(10, 25, "Explorer, you fell into a trap with no way out!"); break;
        case 10: flash(3, 25, "A magical forest grows out of control in this region of Kroz!"); break;
        case 11: flash(14, 25, "The tunnel below contains a magic spell."); break;
        case 18: flash(14, 25, "Adventurer, check the \"Valley of the M\"!"); break;
        case 22: flash(16, 25, "These walls will seek to entrap you!"); break;
        case 24: flash(12, 25, "You have choosen the greedy path Adventurer!"); break;
        case 26:   // invisible walls become visible
            flash(13, 25, "No one has ever made it to the 26th level!");
            flash(7, 25, "You have shown exceptional skills to reach this far...");
            flash(13, 25, "Therefore I grant you the power to see...");
            sweep_tiles(TILE_IWALL, TILE_OWALL3, CH_WALL, 7, 0);
            flash(20, 25, "Behold...your path awaits...");
            break;
        case 30:   // water turns to gold
            lost_prayer();
            flash(6, 25, "\"If goodness is in my heart, that which flows shall...\"");
            sweep_tiles(TILE_RIVER, TILE_NUGGET, CH_NUGGET, 14, 1);
            flash(25, 25, "\"...Turn to Gold!\"");
            break;
        case 32:   // trigger a Block Spell under the player
            flash(14, 25, "Adventurer, your path will be cleared...");
            PF[PX][PY] = TILE_BLOCKSPELL;
            game_move(0, 0, false);
            break;
        case 37:   // rocks become gems
            lost_prayer();
            flash(4, 25, "\"Useless bits of rock, rubble and boulders, shall become...\"");
            sweep_tiles(TILE_ROCK, TILE_GEM, CH_GEM, (uint8_t)GemColor, 4);
            flash(20, 25, "\"...Precious Gems of value!\"");
            break;
        case 40: flash(5, 25, "You'll need two keys from level 38 to complete this level!"); break;
        case 42:   // water becomes breakable blocks
            lost_prayer();
            flash(4, 25, "\"Barriers of water, like barriers in life, can always be...\"");
            sweep_tiles(TILE_RIVER, TILE_ZBLOCK, CH_BLOCK, 6, 4);
            flash(26, 25, "\"...Overcome!\"");
            break;
        case 46: flash(9, 25, "Follow the sequence if you wish to be successful."); break;
        case 48:   // closed walls become gems
            lost_prayer();
            flash(9, 25, "\"A gift can be granted to those who are worthy...\"");
            sweep_tiles(TILE_CWALL1, TILE_GEM, CH_GEM, (uint8_t)GemColor, 4);
            flash(13, 25, "\"...And you are found worthy, Adventurer!\"");
            break;
        case 52: flash(18, 25, "Up 4 steps, then left 16 steps."); break;
        case 54: flash(24, 25, "K stands from Kroz!"); break;
        case 56:   // lava (river tiles) parts
            sweep_tiles(TILE_RIVER, TILE_STOP, ' ', 7, 4);
            flash(17, 25, "The Lava parts to give you access!");
            break;
        case 61:   // trigger an Open-Wall spell under the player
            flash(9, 25, "Walls that block your progress shall be removed...");
            PF[PX][PY] = TILE_OSPELL1;
            game_move(0, 0, false);
            break;
        case 64:   // closed walls become gold
            lost_prayer();
            flash(10, 25, "\"Tnarg yna rerutnevda ohw sevivrus siht raf...\"");
            sweep_tiles(TILE_CWALL1, TILE_NUGGET, CH_NUGGET, 14, 6);
            flash(29, 25, "\"...Dlog!\"");
            break;
        case 66: flash(5, 25, "\"Figurit's Revenge\" appeared in the popular game Jumpman!"); break;
        case 68:
            flash(11, 25, "Suddendly, the lava begins to bubble and flow!");
            LavaFlow = true; LavaRate = 75;
            break;
        case 71:   // reveal the blocks hidden on this level (see display_playfield)
            lost_prayer();
            flash(19, 25, "\"Those not blinded by hate...\"");
            sweep_tiles(TILE_BLOCK, -1, CH_BLOCK, 6, 0);
            flash(20, 25, "\"...will be allowed to see!\"");
            break;
        case 72: {
            flash(6, 25, "You feel the entire chamber shiver for a brief moment...");
            flash(9, 25, "then a message magically appears on the tablet...");
            flash(3, 25, "\"Find the Sacred Tome of Kroz, use it's wisdom to free us...\"");
            // for b:=1 to 25000 do sound(random(5000)+3000) — about a second of noise
            Uint32 end = SDL_GetTicks() + 1000;
            while (SDL_GetTicks() < end) { sound(rand() % 5000 + 3000); SDL_Delay(2); }
            nosound();
            flash(12, 25, "The the tablet disentagrates in your hands!");
            flash(9, 25, "You wonder for a moment what the message meant...");
            flash(6, 25, "And resume you journey no more enlightened than before.");
            break;
        }
        case 74:
            EvapoRate = 30;
            flash(4, 25, "Suddenly an intense heat sweeps over this entire chamber...");
            flash(5, 25, "You begin to sweat profusely and drink some of your water!");
            break;
        case 75:   // pits become rocks
            lost_prayer();
            flash(18, 25, "\"Ttocs Rellim Setalutargnoc Uoy!\"");
            flash(5, 25, "Your palms sweat as the words echo through the chamber...");
            sweep_tiles(TILE_PIT, TILE_ROCK, CH_ROCK, 7, 7);
            flash(16, 25, "...Your eyes widen with anticipation!");
            break;
        default:
            break;
    }
}

// ─── Super Kroz tablets ──────────────────────────────────────────────────────
// Message-only. Return and Temple inline these in Move's Tablet case
// (RETURN.PAS, TEMPLE.PAS); Final Crusade has a Tablet_Message (CRUSADE.PAS).
static void return_tablet_message(int level) {
    switch (level) {
        case 1:  flash(6, 25, "Remember to experiment with every new object on a level."); break;
        case 3:  flash(5, 25, "Only use your valuable Teleports for last chance escapes!"); break;
        case 5:  flash(6, 25, "You're right in the middle of a Lava Flow!  Run for it!"); break;
        case 7:  flash(10, 25, "You'll need the two keys from the previous level!"); break;
        case 9:  flash(5, 25, "The two chests can be yours if you find the hidden spell!"); break;
        case 11: flash(17, 25, "You learn from successful failures."); break;
        case 13: flash(4, 25, "A Creature Generator exists within this chamber--destroy it!"); break;
        case 15: flash(9, 25, "By throwing dirt at someone you only lose ground."); break;
        case 17: flash(6, 25, "The Bubble Creatures knock off three Gems when touched!"); break;
        case 19: flash(3, 25, "Be vigilant Adventurer, the Crown is near, but well protected."); break;
        case 20: flash(8, 25, "You've survived so far, Adventurer.  Can you succeed?"); break;
        default: break;
    }
}

static void temple_tablet_message(int level) {
    switch (level) {
        case 1:  flash(10, 25, "Creatures will die if they touch Crumbled Walls!"); break;
        case 2:  flash(3, 25, "Raid this level for a many supplies as possible, get the Ring."); break;
        case 3:  flash(5, 25, "Many creatures only attack after triggered in some way."); break;
        case 5:  flash(8, 25, "Do you dare go below the Chest, pitiful Adventurer?"); break;
        case 7:  flash(8, 25, "You'll need these precious Keys deeper in the Temple."); break;
        case 9:  flash(6, 25, "Move quick, there's a Creature Generator on this level!"); break;
        case 11: flash(12, 25, "Adventurer, I hope you got this object last."); break;
        case 13: flash(4, 25, "You'll need the 5 keys from a previous level to go further."); break;
        case 15: flash(4, 25, "You should whip the Speed Time spell in front of the stairs."); break;
        case 17: flash(4, 25, "Step diagonally through the doors to get the \"KROZ\" letters."); break;
        case 19: flash(3, 25, "Adventurer, your teleport spells won't take you to the south."); break;
        case 20: flash(3, 25, "You must cross the lava, Adventurer, to obtain the Holy Grail!"); break;
        default: break;
    }
}

static void crusade_tablet_message(int level) {
    switch (level) {
        case 1:  flash(12, 25, "Search carefully the room below, Adventurer!"); break;
        case 3:  flash(7, 25, "Use the \"Boulder\", Luke!  (Creatures don't like them!)"); break;
        case 5:  flash(7, 25, "Be wary, Adventurer, for not all creatures can be seen!"); break;
        case 7:  flash(10, 25, "Adventurer, sometimes Gems can be crystal clear!"); break;
        case 9:  flash(9, 25, "Ah ha, Adventurer, you fell for the obvious trap!"); break;
        case 11: flash(7, 25, "You've done well..so far.  But you shall not succeed!"); break;
        case 13: flash(8, 25, "Invisible creatures patrol this area...stay guarded!"); break;
        case 15: flash(9, 25, "Cross the lava if you dare:  you'll lose 20 Gems!"); break;
        case 17: flash(7, 25, "Things are never as they appear--look for the hidden."); break;
        case 19: flash(7, 25, "Stay on the trail, Adventurer, if you wish to succeed!"); break;
        case 20: flash(9, 25, "You've finally discovered \"The Fountain of Youth!\""); break;
        case 21: flash(7, 25, "Follow the secret passage, Adventurer--or die trying!"); break;
        case 22: flash(7, 25, "Are you sure you kwow where you're going, Adventurer?"); break;
        case 24: flash(11, 25, "Act quickly, or be forever trapped in Lava!!!"); break;
        case 25: flash(6, 25, "So close, Adventurer.  (The top, left corner might help.)"); break;
        default: break;
    }
}

// ─── tablet_message ──────────────────────────────────────────────────────────
// Dispatches to the active game's Tablet_Message.  Caverns and Dungeons have an
// empty Tablet_Message (their maps have no tablets).
static void kingdom_tablet_message(int level);

void tablet_message(int level) {
    if (level_set_is("lost") || level_set_is("lost_demo")) lost_tablet_message(level);
    else if (level_set_is("kingdom"))                       kingdom_tablet_message(level);
    else if (level_set_is("return"))                        return_tablet_message(level);
    else if (level_set_is("temple"))                        temple_tablet_message(level);
    else if (level_set_is("crusade"))                       crusade_tablet_message(level);
}

// Port of KINGDOM5.INC Tablet_Message.
static void kingdom_tablet_message(int level) {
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
