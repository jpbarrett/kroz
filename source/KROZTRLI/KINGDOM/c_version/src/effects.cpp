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
#include "highscore.hpp"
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
    // Already dead (or quitting) this game: several hits can land in one tick
    // (creature loops, walking into a creature); show the death once.
    if (Restart || Done) return;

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

    high_score(true);       // KINGDOM1.INC Dead ends with High_Score(true)
}

// ─── tome_message ─────────────────────────────────────────────────────────────
// Caverns/Dungeons name their own treasure; Lost Adventures (LOST1.LEV) tells
// the story of the Sacred Tome.
void tome_message() {
    if (level_set_is("lost") || level_set_is("lost_demo")) {
        flash(9, 25, "You reach out to grab the Tome--an ancient book...");
        flash(8, 25, "that you hope will reveal the many secrets of Kroz.");
        flash(5, 25, "Suddenly, you feel a surge of electricity as you grasp...");
        flash(8, 25, "the Tome.  Your skin crawls and your vision blurrs!");
        flash(17, 25, "You decide to put the Tome back...");
        flash(11, 25, "You slowly raise it over it's pedestal and...");
        flash(7, 25, "tenderly place it on the sacred resting place, then...");
        flash(5, 25, "saddened, you slowly turn to walk away.......forever......");
        flash(30, 25, " BUT... ");
        flash(6, 25, "then you remember why you came here in the first place!");
        flash(7, 25, "So you grab the book and stick it in you duffel bag...");
        return;
    }
    flash(6, 25, " You reach out to grab the object of your long quest... ");
    if (level_set_is("caverns"))       flash(18, 25, " the Priceless Amulet of Kroz. ");
    else if (level_set_is("dungeons")) flash(19, 25, " the Magical Staff of Kroz. ");
    else                               flash(19, 25, " the Magical Amulet of Kroz. ");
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
// Stairs on the game's last level.  Ports End_Routine (KINGDOM1.INC,
// CAVERNS1.INC, DUNGEON1.INC, LOST1.LEV) and the Super Kroz equivalent in the
// Stairs case of RETURN/TEMPLE/CRUSADE.PAS, each followed by its Won banner.
// (High_Score isn't ported; the banner waits for a key, then the game restarts.)
static void wait_any_key() {
    clear_keys();
    while (!keypressed()) delay_ms(10);
    clear_keys();
}

// "Your X are worth N points each..." tally: add `pts` per item.
static void tally(int x, const char* msg, int count, int freq0, int step, int pts, int delay) {
    draw_string(x, 25, msg, 15, 0);
    renderer_present();
    for (int i = 1; i <= count; i++) {
        sound(i * step + freq0); Score += pts; update_info(); renderer_present(); delay_ms(delay);
    }
    nosound();
    wait_any_key();
    restore_border();
}

// Expanding-rectangle wipe in GemColor then black (window()/clrscr loops).
static void ending_wipe() {
    for (int pass = 0; pass < 2; pass++) {
        for (int r = 1; r <= 30; r++) {
            int x1 = 32 - r, x2 = 35 + r, y1 = 12 - r / 3, y2 = 14 + r / 3;
            draw_fill_rect(x1 < 2 ? 2 : x1, y1 < 2 ? 2 : y1, x2 > 65 ? 65 : x2, y2 > 24 ? 24 : y2,
                           pass == 0 ? (uint8_t)GemColor : 0);
            if (pass == 1) sound(r * 45);
            if (r % 5 == 0) renderer_present();
        }
    }
    nosound();
}

struct Epilogue {
    const char* title;              // drawn at screen (26, title_row)
    int title_row;
    const char* const* lines;       // body text, from screen row `body_row`
    int nlines, body_row;
    uint8_t body_fg;
    const char* tail[3];            // trailing lines (next game / ad)
    int tail_row[3];
    uint8_t tail_fg[3];
};

static const char* const EP_KINGDOM[] = {
    "   For years you've waited for such a wonderful archaeological",
    " discovery. And now you possess one of the greatest finds ever!",
    "   The Magical Amulet will bring you great fame, and even more",
    " so if you ever learn how to harness the Amulet's magical",
    " abilities.  For now it must wait, though, for Kroz is a huge",
    " place, and still mostly unexplored.",
    "   Even with the many dangers that await, you feel another",
    " expedition is in order.  You must leave no puzzle unsolved, no",
    " treasure unfound--to quit now would leave the job unfinished.",
    "   So you plan for a good night's rest, and think ahead to",
    " tomorrow's new journey.  What does the mysterious kingdom of",
    " Kroz have waiting for you, what type of new creatures will",
    " try for your blood, and what kind of brilliant treasure does",
    " Kroz protect.  Tomorrow will tell...",
};
static const char* const EP_CAVERNS[] = {
    "   For years you've waited for such a wonderful archaeological",
    " discovery. And now you possess one of the greatest finds ever!",
    "   The Priceless Amulet will bring you the recognition you",
    " deserve.  For now it is your most impressive discovery, and",
    " should be studied closely.  That must wait though, for Kroz is",
    " a huge place, and still mostly unexplored.",
    "   Even with the many dangers that await, you feel another",
    " expedition is in order.  You must leave no puzzle unsolved, no",
    " treasure unfound--to quit now would leave the job unfinished.",
    "   So you plan for a good night's rest, and think ahead to",
    " tomorrow's new journey.  What does the mysterious Dungeons of",
    " Kroz have waiting for you, what type of new creatures will",
    " try for your blood, and what kind of brilliant treasure does",
    " Kroz protect.  Tomorrow will tell...",
};
static const char* const EP_DUNGEONS[] = {
    "   For years you've waited for such a wonderful archaeological",
    " discovery. And now you possess one of the greatest finds ever!",
    "   The Magical Staff will bring you even more recognition than",
    " the Priceless Amulet you previously found in the depths of",
    " Kroz.  However, Kroz is still mostly unexplored, and you have",
    " reason to believe that even more fabulous treasures lie below.",
    "   Therefore, it doesn't take much to convince you that another",
    " expedition is in order.  You must leave no puzzle unsolved, no",
    " treasure unfound--to quit now would be a coward's choice.",
    "   So you plan for a good night's rest, and think ahead to",
    " tomorrow's new journey.  What does the mysterious Kingdom of",
    " Kroz have waiting for you, what type of new creatures will",
    " try for your blood, and what new brilliant treasure does",
    " Kroz protect.  Tomorrow will tell...",
};
static const char* const EP_LOST[] = {
    "   Carefully, you place the ancient tome on your table and open",
    " to the first page.  You read the book intently, quickly",
    " deciphering the archaic writings.",
    "   You learn of Lord Dullwit, the once powerful and benevolent",
    " ruler of Kroz, who sought wealth and education for his people.",
    " The magnificent kingdom of Kroz was once a great empire, until",
    " it was overthrown by an evil Wizard, who wanted the riches of",
    " Kroz for himself.",
    "   Using magic beyond understanding, the Wizard trapped Lord",
    " Dullwit and his people in a chamber so deep in Kroz that any",
    " hope of escape was fruitless.",
    "   The Wizard then built hundreds of deadly chambers that would",
    " stop anyone from ever rescuing the good people of Kroz.",
    "   Once again your thoughts becomes clear:  To venture into the",
    " depths once more and set free the people of Kroz, in:",
};
static const char* const EP_CRUSADE[] = {
    "   As you were magically lifted from the lower depths of Kroz",
    " you noticed a possible new tunnel.  You make a mental note",
    " to look into this matter at a later time.  You realize",
    " no one else could survive the kingdom of Kroz--which means",
    " it's up to you!  (It's a tough job, but it's a living.)",
    "",
    "   Meanwhile, you drink from the the cup of water you collected",
    " from the magical Fountain.  Health is restored to your beaten",
    " body.  You feel young again.  Vibrant and charged with energy",
    " you head back to your village hut to examine the findings from",
    " this latest expedition--and to plot out your next journey into",
    " the vast underground of Kroz.",
    "",
    "   Afterall, you can't keep a good adventurer down! (Or up?)",
};
#define N(a) (int)(sizeof(a) / sizeof((a)[0]))

// Kroz trilogy / Lost layout inside window(2,2,65,24): title at window row 2,
// body from row 5, a blank row, then the next-game and ad lines (screen = +1).
#define HUT(lines, next, ad) { "BACK AT YOUR HUT", 3, lines, N(lines), 6, 15, \
    { next, ad, nullptr }, { 6 + N(lines) + 1, 6 + N(lines) + 2, 0 }, { 14, 15, 0 } }

static const Epilogue* epilogue_for_game() {
    static const Epilogue KINGDOM  = HUT(EP_KINGDOM,
        "                         RETURN TO KROZ",
        "        ( Now available -- $7.50 or write for details. )");
    static const Epilogue CAVERNS  = HUT(EP_CAVERNS,
        "                        DUNGEONS OF KROZ",
        "        ( Now available -- $7.50 or write for details. )");
    static const Epilogue DUNGEONS = HUT(EP_DUNGEONS,
        "                        KINGDOM OF KROZ",
        "        ( Now available -- $7.50 or write for details. )");
    static const Epilogue LOST     = HUT(EP_LOST,
        "                  THE UNDERGROUND EMPIRE OF KROZ",
        "               (Coming in 1991 -- call for details)");
    // Crusade's text runs one line past the 23-row window, so it scrolls up
    // by one: window row r lands on screen row r.
    static const Epilogue CRUSADE  = { "THE END OF KROZ?", 2, EP_CRUSADE, N(EP_CRUSADE), 5, 15,
        { "   Coming by January 1, 1990:  THE LOST ADVENTURES OF KROZ",
          "                               75 all-new levels, $20 + $2",
          "   Thank you for exploring my games.   -- Scott Miller" },
        { 21, 22, 24 }, { 11, 11, 11 } };
    if (level_set_is("caverns"))  return &CAVERNS;
    if (level_set_is("dungeons")) return &DUNGEONS;
    if (level_set_is("lost") || level_set_is("lost_demo")) return &LOST;
    if (level_set_is("crusade"))  return &CRUSADE;
    if (level_set_is("return") || level_set_is("temple")) return nullptr;   // straight to Won
    return &KINGDOM;
}

static void show_epilogue(const Epilogue& e) {
    ending_wipe();
    draw_fill_rect(2, 2, 65, 24, 1);
    draw_string(26, e.title_row, e.title, 14, 1);
    draw_string(26, e.title_row + 1, "\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4", 14, 1);
    for (int i = 0; i < e.nlines; i++) draw_string(2, e.body_row + i, e.lines[i], e.body_fg, 1);
    for (int i = 0; i < 3; i++)
        if (e.tail[i]) draw_string(2, e.tail_row[i], e.tail[i], e.tail_fg[i], 1);
    renderer_present();
    clear_keys();
    flash(21, 25, "Press any key, Adventurer.");
}

// Won: banner on the border's top row (x, text and colour per game), then the
// high-score table (Won calls High_Score(false)).
static void show_won_banner() {
    struct Banner { const char* key; int x; const char* text; uint8_t fg; };
    static const Banner BANNERS[] = {
        {"kingdom",   5, "YOUR QUEST FOR THE MAGICAL AMULET OF KROZ WAS SUCCESSFUL!!",   15},
        {"caverns",   4, "YOUR QUEST FOR THE PRICELESS AMULET OF KROZ WAS SUCCESSFUL!!", 15},
        {"dungeons",  5, "YOUR QUEST FOR THE MAGICAL STAFF OF KROZ WAS SUCCESSFUL!!",    15},
        {"lost",      6, "YOUR QUEST FOR THE ANCIENT TOME OF KROZ WAS SUCCESSFUL!!",      0},
        {"lost_demo", 6, "YOUR QUEST FOR THE ANCIENT TOME OF KROZ WAS SUCCESSFUL!!",      0},
        {"return",   10, "YOUR QUEST FOR THE CROWN OF KROZ WAS SUCCESSFUL!",             15},
        {"temple",   12, "YOUR QUEST FOR THE HOLY GRAIL WAS SUCCESSFUL!",                15},
        {"crusade",   8, "YOUR QUEST FOR THE FOUNTAIN OF YOUTH WAS SUCCESSFUL!",         15},
    };
    border();
    clear_keys();
    for (const Banner& b : BANNERS)
        if (level_set_is(b.key)) { draw_string(b.x, 1, b.text, b.fg, (uint8_t)BB); break; }
    renderer_present();
    high_score(false);
}

void end_routine() {
    foot_step(); delay_ms(300);
    foot_step(); delay_ms(300);
    foot_step();

    // "Oh no, something strange is happening!"
    for (int x = 1; x <= 250; x++) {
        sound(rand() % 3000 + x);
        draw_cell(PX, PY, CH_PLAYER, 14, (uint8_t)(rand() % 8));
        draw_string(15, 25, "Oh no, something strange is happening!", (uint8_t)(rand() % 16), 0);
        if (x % 4 == 0) { renderer_present(); delay_ms(5); }
    }
    for (int i = 2200; i >= 20; i -= 10) { sound(rand() % i); if (i % 200 == 0) delay_ms(5); }
    for (int x = 1; x <= 650; x++) {
        sound(x * 3);
        draw_cell(PX, PY, (uint8_t)(220 + rand() % 4), 14, 0);
        if (x % 8 == 0) { renderer_present(); delay_ms(2); }
    }
    nosound();
    draw_cell(PX, PY, CH_STAIRS, 16, 2);
    restore_border();
    flash(14, 25, "You are magically transported from Kroz!");
    clear_keys();

    tally(15, "Your Gems are worth 100 points each...",              Gems,      100,  8,   10, 20);
    tally(15, "Your Whips are worth 100 points each...",             Whips,     200, 10,   10, 20);
    tally( 9, "Your Teleport Scrolls are worth 200 points each...",  Teleports, 300, 12,   20, 30);
    tally(14, "Your Keys are worth 10,000 points each...",           Keys,      100, 30, 1000, 50);

    if (const Epilogue* e = epilogue_for_game()) show_epilogue(*e);
    show_won_banner();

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
