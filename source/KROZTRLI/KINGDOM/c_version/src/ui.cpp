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



// ui.cpp — HUD, text, border (ports of KINGDOM1.INC / KINGDOM4.INC)
#include "ui.hpp"
#include "globals.hpp"
#include "renderer.hpp"
#include "input.hpp"
#include "audio.hpp"
#include "types.hpp"
#include "level_select.hpp"
#include <cstdio>
#include <cctype>
#include <cstring>

// ─── Text output ─────────────────────────────────────────────────────────────
void ui_print(int x, int y, const char* msg, uint8_t fg, uint8_t bg) {
    draw_string(x, y, msg, fg, bg);
}

// Print a number right-justified in the HUD column (col 69-77), row y.
// Mirrors Pascal PrintNum: clears cols 70-76, then writes the number centred.
// If y==2 (Score row) and Score>0, appends a '0' (score is stored /10).
// If y==11 (Whips row) and WhipPower > 2, appends '+N' suffix.
void ui_print_num(int y, int32_t num) {
    // Clear the number area
    draw_string(70, y, "       ", 4, 7);

    char buf[32];
    if (y == 2 && Score > 0) {
        snprintf(buf, sizeof(buf), "%d0", (int)num);
    } else if (y == 11 && WhipPower > 2) {
        snprintf(buf, sizeof(buf), "%d+%d", (int)num, WhipPower - 2);
    } else {
        snprintf(buf, sizeof(buf), "%d", (int)num);
    }

    // Centre within columns 70-76 (7 chars wide), matching Pascal logic:
    //   gotoxy(73 - length(StrVal) div 2, ypos)
    int len = (int)strlen(buf);
    int col = 73 - len / 2;
    draw_string(col, y, buf, 4, 7);
}

// ─── Flash message ───────────────────────────────────────────────────────────
// Cycles foreground colour 13→15→13… on row y, column x, until key pressed.
void flash(int x, int y, const char* msg) {
    clear_keys();
    uint8_t counter = 13;
    while (!keypressed()) {
        counter = (counter >= 15) ? 13 : counter + 1;
        draw_string(x, y, msg, counter, 0);
        renderer_present();
        SDL_Delay(20);
    }
    restore_border();
}

// ─── Raw-key prompts ─────────────────────────────────────────────────────────
// For questions whose answers the game's key map would turn into moves
// (N = down-left) or reject (A/B/C): read the key straight from SDL.
// Window close counts as Escape.  Only fresh key presses count: events stamped
// before the prompt appeared (a movement key still in SDL's queue) and
// auto-repeats of a held key are ignored, so they can't answer the question.
static SDL_Keycode poll_raw_key(Uint32 since) {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) return SDLK_ESCAPE;
        if (ev.type == SDL_KEYDOWN && !ev.key.repeat &&
            SDL_TICKS_PASSED(ev.key.timestamp, since))      // pressed at/after `since`
            return ev.key.keysym.sym;
    }
    return SDLK_UNKNOWN;
}

SDL_Keycode flash_key(int x, int y, const char* msg) {
    const Uint32 since = SDL_GetTicks();
    clear_keys();
    uint8_t counter = 13;
    SDL_Keycode k = SDLK_UNKNOWN;
    while (k == SDLK_UNKNOWN) {
        counter = (counter >= 15) ? 13 : counter + 1;
        draw_string(x, y, msg, counter, 0);
        renderer_present();
        SDL_Delay(20);
        k = poll_raw_key(since);
    }
    restore_border();
    return k;
}

SDL_Keycode wait_raw_key() {
    const Uint32 since = SDL_GetTicks();
    clear_keys();
    renderer_present();
    SDL_Keycode k;
    while ((k = poll_raw_key(since)) == SDLK_UNKNOWN) SDL_Delay(10);
    return k;
}

// ─── Border ──────────────────────────────────────────────────────────────────
// Draws the 4-sided playfield border (cols 1-66, rows 1-25) in random colours.
// Matches Pascal Border in KINGDOM1.INC lines 339-360.
void border() {
    BC = (rand() % 8) + 8;   // bright colour (8-15)
    BB = (rand() % 7) + 1;   // background (1-7)

    // Top and bottom rows
    for (int i = 1; i <= 66; i++) {
        draw_cell(i, 1,  CH_BLOCK, BC, BB);
        draw_cell(i, 25, CH_BLOCK, BC, BB);
    }
    // Left and right columns
    for (int i = 2; i <= 24; i++) {
        draw_cell(1,  i, CH_BLOCK, BC, BB);
        draw_cell(66, i, CH_BLOCK, BC, BB);
    }
}

// Redraws just the bottom border row (used after flash messages).
// Matches Pascal Restore_Border lines 362-368.
void restore_border() {
    for (int x = 2; x <= 65; x++)
        draw_cell(x, 25, (uint8_t)178, BC, BB);  // 178 = ▓ = CH_BLOCK
}

// ─── HUD ─────────────────────────────────────────────────────────────────────
// Draws the static label text in the right panel (cols 67-80, rows 1-25).
// Matches the col/print calls at end of Init_Screen (KINGDOM4.INC lines 159-174).
void draw_hud_labels() {
    // Fill right panel background (cols 67-80)
    draw_fill_rect(67, 1, 80, 25, 1);   // CGA blue background

    // Yellow label text
    ui_print(71,  1, "Score",     14, 1);
    ui_print(71,  4, "Level",     14, 1);
    ui_print(71,  7, "Gems",      14, 1);
    ui_print(71, 10, "Whips",     14, 1);
    ui_print(69, 13, "Teleports", 14, 1);
    ui_print(71, 16, "Keys",      14, 1);

    // OPTIONS header
    draw_fill_rect(70, 19, 79, 19, 4);   // red background
    ui_print(70, 19, "OPTIONS", 11, 4);

    // Command hints — bright initial letter, then normal text
    auto hint = [&](int row, char letter, const char* rest) {
        char lb[2] = {letter, '\0'};
        draw_cell(70, row, (uint8_t)letter, 15, 1);
        draw_string(71, row, rest, 7, 1);
    };
    hint(20, 'W', "hip");
    hint(21, 'T', "eleport");
    hint(22, 'P', "ause");
    hint(23, 'Q', "uit");
    hint(24, 'S', "ave");
    hint(25, 'R', "estore");
}

// Refresh all live HUD numbers.
// Matches Pascal Update_Info (KINGDOM1.INC lines 326-337).
void update_info() {
    // HUD background is blue (1), number text is red on blue (fg=4 bg=7 in Pascal
    // means textcolor(4), textbackground(7) = red on white — but in the right panel
    // the background was set to blue(1).  We match the Pascal visual: numbers use
    // col(4,7) bak(7,0) which renders as dark-red on white in original.  In our
    // port we keep the same pair so it stands out from the blue labels.
    g_fg = 4; g_bg = 7;

    ui_print_num(2,  Score);
    ui_print_num(5,  Level);

    // Gems: low count (≤9) shown in bright red/yellow to warn player
    if (Gems > 9) {
        g_fg = 4; g_bg = 7;
        ui_print_num(8, Gems);
    } else {
        g_fg = 20 & 15;  // Pascal col(20,23) in color mode = col(20): high nibble stripped
        // In original DOS: textattr = (bg<<4)|fg; col(20) = textcolor(20) → 20&0xF = 4 (red)
        // We'll just use bright red (12) on white (7) for the warning
        draw_string(70, 8, "       ", 12, 7);
        char buf[16]; snprintf(buf, sizeof(buf), "%d", Gems);
        int col = 73 - (int)strlen(buf) / 2;
        draw_string(col, 8, buf, 12, 7);
    }

    ui_print_num(11, Whips);
    ui_print_num(14, Teleports);
    ui_print_num(17, Keys);

    g_fg = 7; g_bg = 0;
}

// ─── Per-game title screen text ──────────────────────────────────────────────
// From each game's Title procedure (KINGDOM3.INC, CAVERNS3.INC, DUNGEON3.INC,
// LOST3.TIT, RETURN.TIT, TEMPLE.TIT, CRUSADE.TIT).
struct TitleText {
    const char* key;
    int         bar_x;          // flashing title / red bar position (row 2 / 3)
    const char* bar;            // flashing title text
    const char* story[6];       // rows 9-14
    const char* through;        // end of the "move yourself (☻)" line
    char        secret;         // secret-mode key: 'X' (Kroz trilogy) or '!'
};

static const TitleText TITLES[] = {
    {"kingdom", 30, " KINGDOM OF KROZ II ", {
        "  Kingdom of Kroz is a game of adventure, exploration and survival.   You are",
        "  a fearless archaeologist in search of the Magical Amulet,  hidden somewhere",
        "  deep in the vast and dangerous underground kingdom.   You enter the kingdom",
        "  through a secret tunnel and ignite your brass lantern. Your only protection",
        "  is a worn leather whip and your ingenuity.  Sweat beading on your forehead,",
        "                you embark on a journey that may be your last..."},
        ") through the kingdom.", 'X'},
    {"caverns", 30, " CAVERNS OF KROZ II ", {
        "  Caverns of Kroz is a game of adventure, exploration and survival.  You're a",
        "  feerless archaeologist in search of the Priceless Amulet,  hidden somewhere",
        "  deep in the vast and dangerous underground caverns.   You enter the caverns",
        "  through a secret tunnel and ignite your brass lantern. Your only protection",
        "  is a worn leather whip and your ingenuity.  Sweat beading on your forehead,",
        "                you embark on a journey that may be your last..."},
        ") through the Caverns.", 'X'},
    {"dungeons", 29, " DUNGEONS OF KROZ II ", {
        "  Dungeons of Kroz is a game of adventure, exploration and survival.  You are",
        "  an intrepid archaeologist in search of the Magical Staff,  hidden somewhere",
        "  deep in the vast and dangerous underground dungeons. You enter the dungeons",
        "  through a secret tunnel and ignite your brass lantern. Your only protection",
        "  is a worn leather whip and your ingenuity.  Sweat beading on your forehead,",
        "                you embark on a journey that may be your last..."},
        ") through the dungeons.", 'X'},
    {"return", 32, " RETURN TO KROZ ", {
        "  In your search for the precious Crown within the mysterious kingdom of Kroz",
        "  you have blundered upon a secret passage leading deep into the Earth.  With",
        "  your worn lantern you journey downward void of fear,  sweat beading on your",
        "  forehead as you anticipate great treasures.  Undoubtedly, the Crown must be",
        "  guarded by unspeakable dangers.  Still, armed with a whip and great courage",
        "           you decide to continue your quest, and journey downward..."},
        ") through the kingdom.", '!'},
    {"temple", 32, " TEMPLE OF KROZ ", {
        "  You've discovered a new passage leading deep into the trecherous kingdom of",
        "  Kroz.  A message reveals that the Holy Grail awaits somewhere below.   With",
        "  your worn lantern you journey downward void of fear,  sweat beading on your",
        "  forehead as you anticipate great treasures.  Undoubtedly, the Grail must be",
        "  guarded by unspeakable dangers.  Still, armed with a whip and great courage",
        "           you decide to continue your quest, and journey downward..."},
        ") through the kingdom.", '!'},
    {"crusade", 26, " THE FINAL CRUSADE OF KROZ ", {
        "  Battered and worn from your last adventures in the vast kingdom of Kroz you",
        "  have decided to venture the underground just one last time.  Secret writing",
        "  reveals the presence of the most fantastic treasure of all waiting beneath.",
        "  So,  once again you grab your whip and crawl through the secret passageway.",
        "  Can you survive? Will the many traps and creatures finally take their toll?",
        "            In your heart you know you must go on, one last time..."},
        ") through the kingdom.", '!'},
    {"lost", 25, " THE LOST ADVENTURES OF KROZ ", {
        "  Revitalized from the Fountain of Youth you uncovered in your last adventure",
        "  through Kroz,  you decide it's time once again to explore the vast mystical",
        "  kingdom.  From your last journey through the underground world of Kroz, you",
        "  noticed a new tunnel that requires further investigation.  What new mystery",
        "  awaits below?  Your adrenaline level rises as you decend the secret tunnels",
        "               that lead into the heart of Kroz.  One more time..."},
        ") through the kingdom.", '!'},
};

static const TitleText& title_text() {
    const char* key = level_set_is("lost_demo") ? "lost" : g_level_set->key;   // same title
    for (const TitleText& t : TITLES)
        if (strcmp(t.key, key) == 0) return t;
    return TITLES[0];
}

// Rows 1-20 for the selected game: bars, credits, story and hints.
static void draw_title_body() {
    const TitleText& t = title_text();
    draw_fill_rect(1, 1, 80, 20, 1);
    draw_string(28,  1, "Apogee Software Presents",    14, 1);
    int w = (int)strlen(t.bar);
    draw_fill_rect(t.bar_x, 3, t.bar_x + w - 1, 3, 4);   // red bar, title width
    draw_string(25,  5, "An Apogee Software Production", 15, 1);
    draw_string(28,  7, "Created by Scott Miller",       15, 1);

    for (int i = 0; i < 6; i++) draw_string(1, 9 + i, t.story[i], 3, 1);

    const char* move = "         Use the cursor keys to move yourself (";
    draw_string(1, 17, move, 10, 1);
    int px = 1 + (int)strlen(move);
    draw_cell(px, 17, CH_PLAYER, 14, 1);
    draw_string(px + 1, 17, t.through, 10, 1);
    draw_string(1, 18, "            Use your whip (press W) to destroy all nearby creatures.", 10, 1);
    draw_string(1, 19, "       You are on your own to discover what other mysteries await--some", 10, 1);
    draw_string(1, 20, "                           helpful, others deadly...", 10, 1);
}

// Rows 15-16 (between the story and the movement hints): the original Kroz
// movement keys, plus Shift + two arrows for diagonals on keyboards without
// Home/End/PgUp/PgDn or a numpad.
static void draw_key_help() {
    static const char* const L1 = "Keys:  U I O = up-left, up, up-right    J K = left, right";
    static const char* const L2 = "N M , = down-left, down, down-right    Shift+Up+Right = up-right, etc.";
    draw_fill_rect(1, 15, 80, 16, 1);
    draw_string(41 - (int)strlen(L1) / 2, 15, L1, 11, 1);
    draw_string(41 - (int)strlen(L2) / 2, 16, L2, 11, 1);
}

// Rows 24-25: which game's levels will be played, and how to change it.
static void draw_game_choice() {
    char line[81];
    snprintf(line, sizeof line, "Game: %s", g_level_set->title);
    draw_fill_rect(1, 24, 80, 24, 1);
    int len = (int)strlen(line);
    draw_string(40 - len / 2, 24, line, 15, 1);
    draw_string(30, 25, "Press G to change game", 7, 1);
}

// ─── Title / difficulty-selection screen ─────────────────────────────────────
// Port of each game's Title() story screen (KINGDOM3.INC lines 74-125 etc.).
// Draws a blue-background info screen with a flashing title bar.  Waits until
// the player presses a valid difficulty key, then sets Difficulty and shows the
// chosen mode name.  Polls SDL events directly (bypassing the game input queue)
// because N/E/A/X overlap with movement bindings in translate_key().
void title_screen() {
    renderer_clear();
    draw_fill_rect(1, 1, 80, 25, 1);  // blue background
    draw_title_body();

    // Difficulty prompt (Pascal lines 100-104)
    draw_string(13, 22, "Are you a ",          14, 1);
    draw_cell  (23, 22, 'N',                   15, 1);
    draw_string(24, 22, "ovice, an ",           14, 1);
    draw_cell  (34, 22, 'E',                   15, 1);
    draw_string(35, 22, "xperienced or an ",    14, 1);
    draw_cell  (52, 22, 'A',                   15, 1);
    draw_string(53, 22, "dvanced player?",      14, 1);

    // Flash title bar and wait for a valid difficulty key (Pascal lines 108-114).
    // We poll SDL_PollEvent directly here because N/E/A/X are remapped to
    // movement codes in the game's translate_key(), so get_key() won't help.
    char chosen = 0;
    draw_key_help();
    draw_game_choice();
    while (!chosen) {
        const TitleText& t = title_text();
        draw_string(t.bar_x, 2, t.bar, (uint8_t)(rand() % 16), 0);
        renderer_present();
        SDL_Delay(50);

        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                Done = true;
                return;
            }
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode sym = ev.key.keysym.sym;
                bool bang = sym == SDLK_EXCLAIM ||
                            (sym == SDLK_1 && (ev.key.keysym.mod & KMOD_SHIFT));
                switch (sym) {
                    case SDLK_n:
                    case SDLK_SPACE:
                    case SDLK_RETURN:
                    case SDLK_KP_ENTER: chosen = 'N'; break;
                    case SDLK_e:        chosen = 'E'; break;
                    case SDLK_a:        chosen = 'A'; break;
                    case SDLK_g:        // choose which Kroz game's levels to play
                        cycle_level_set();
                        draw_title_body();
                        draw_key_help();
                        draw_game_choice();
                        sound(500); SDL_Delay(30); nosound();
                        break;
                    default: break;
                }
                // Secret mode: X in the Kroz trilogy, ! in Lost Adventures and Super Kroz.
                char secret = title_text().secret;
                if ((secret == 'X' && sym == SDLK_x) || (secret == '!' && bang)) chosen = 'X';
            }
        }
    }

    sound(700); SDL_Delay(100); nosound();

    // Clear the prompt row and display the chosen mode name (Pascal lines 116-124).
    draw_fill_rect(13, 22, 68, 22, 1);
    switch (chosen) {
        case 'E': Difficulty = 5; draw_string(34, 22, "EXPERIENCED", 14, 1); break;
        case 'A': Difficulty = 2; draw_string(36, 22, "ADVANCED",    14, 1); break;
        case 'X': Difficulty = 9; draw_string(34, 22, "SECRET MODE", 14, 1); break;
        default:  Difficulty = 8; draw_string(37, 22, "NOVICE",      14, 1); break;
    }

    renderer_present();
    SDL_Delay(800);
}

// ─── Init_Screen ─────────────────────────────────────────────────────────────
// Resets all game state and draws the initial HUD.
// Port of KINGDOM4.INC Init_Screen (lines 88-175), minus the Title() call.
void init_screen() {
    Slow_ch    = (char)142;   // Ä in CP437
    Medium_ch  = (char)153;   // Ö in CP437
    Fast_ch    = (char)234;   // Ω in CP437
    Restart    = false;
    Score      = 0;
    Level      = 1;
    Whips      = 0;
    Teleports  = 0;
    Keys       = 0;
    WhipPower  = 2;

    switch (Difficulty) {
        case 9: Gems=250; Whips=100; Teleports=50; Keys=1; WhipPower=3; break;
        case 8: Gems=20;  Whips=10;  break;
        case 5: Gems=15;  break;
        case 2: Gems=10;  break;
        default: Gems=20; Whips=10; break;
    }

    FloorPattern  = false;
    Replacement   = 0;
    Bonus         = 0;
    LavaFlow      = false;
    LavaRate      = 0;
    EvapoRate     = 0;
    MagicEWalls   = false;
    GravOn        = false;
    GravRate      = 20;
    GravCounter   = 0;
    TreeRate      = -1;
    HideRock      = false;
    HideStairs    = false;
    HideLevel     = false;
    HideCreate    = false;
    HideOpenWall  = false;
    HideTrap      = false;
    HideGems      = false;
    HideMBlock    = false;

    g_FoundSet.reset();
    if (Difficulty == 2 || Difficulty == 9)
        g_FoundSet.set(); // set all bits

    GenNum     = 0;
    Sideways   = false;
    OneMove    = false;
    GenFactor  = 28;  // always use FastPC value in SDL port

    if (MixUp) {
        Gems       = 60;
        Whips      = 30;
        Teleports  = 15;
        Keys       = 2;
        g_FoundSet.set();
    }

    PX = rand() % X_SIZE + X_BOT;
    PY = rand() % Y_SIZE + Y_BOT;

    // Timer speeds (using FastPC values throughout since we have real timing)
    BTime = 9;  STime = 10;  MTime = 8;  FTime = 6;
    SkipTime = 0;

    for (int i = 1; i <= T_MAX; i++) T[i] = -1;
    T[1] = 5;  T[2] = 6;  T[3] = 7;  T[8] = 6;

    // Draw right panel
    draw_hud_labels();
    update_info();
}
