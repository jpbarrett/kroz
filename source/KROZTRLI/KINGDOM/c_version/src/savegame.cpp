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



// savegame.cpp — Save (S) and Restore (R) commands.
// Ports of the Save/Restore cases of Player_Move in KINGDOM.PAS, CAVERNS.PAS,
// DUNGEONS.PAS and LOST.PAS (three slots, A/B/C) and RETURN.PAS, TEMPLE.PAS and
// CRUSADE.MON (one file).  Each file holds one SaveType record: the values
// captured when the current level began (I_Score, I_Gems, ...), so restoring
// restarts that level, as in the original.
#include "savegame.hpp"
#include "data_dir.hpp"
#include "level_select.hpp"
#include "globals.hpp"
#include "types.hpp"
#include "ui.hpp"
#include "audio.hpp"
#include "input.hpp"
#include "renderer.hpp"
#include "levels.hpp"
#include "playfield.hpp"
#include "player.hpp"
#include <SDL2/SDL.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

// File name for the active game: prefix + slot letter + ".SAV" (multi-slot),
// or a fixed name.  The ADVKROZ build used LOST-x.SAV too; it gets its own
// prefix here so its saves never load into the full game's (different) levels.
struct SaveNaming { const char* key; const char* name; bool slots; };
static const SaveNaming NAMES[] = {
    {"kingdom",   "KINGDOM", true},  {"caverns", "CAVERNS", true},
    {"dungeons",  "DUNGEON", true},  {"lost",    "LOST-",   true},
    {"lost_demo", "LOSTD-",  true},
    {"return",    "RETURN.SAV",  false}, {"temple", "TEMPLE.SAV", false},
    {"crusade",   "CRUSADE.SAV", false},
};

static const SaveNaming& naming() {
    for (const SaveNaming& n : NAMES)
        if (level_set_is(n.key)) return n;
    return NAMES[0];
}

static std::string save_file(char slot) {
    const SaveNaming& n = naming();
    std::string f = n.name;
    if (n.slots) { f += slot; f += ".SAV"; }
    return game_data_path(f);
}

// "Pick which letter to ... from: A, B or C?"  Returns 'A'..'C', or 0 on Escape.
static char pick_slot(int x, const char* prompt) {
    draw_string(x, 25, prompt, 15, 0);
    SDL_Keycode k = wait_raw_key();
    restore_border();
    if (k == SDLK_ESCAPE) return 0;
    if (k == SDLK_b) return 'B';
    if (k == SDLK_c) return 'C';
    return 'A';
}

void save_game() {
    const bool slots = naming().slots;
    SDL_Keycode yn = slots ? flash_key(15, 25, " Are you sure you want to SAVE (Y/N)? ")
                           : flash_key(16, 25, "Are you sure you want to SAVE (Y/N)?");
    if (yn == SDLK_n || yn == SDLK_ESCAPE) return;

    char slot = 'A';
    if (slots) {
        slot = pick_slot(11, " Pick which letter to SAVE to: A, B or C?  A  ");
        if (!slot) { restore_border(); return; }
    }

    SaveType s{};
    s.S_Level      = Level;
    s.S_Score      = (int32_t)I_Score;
    s.S_Gems       = I_Gems;
    s.S_Whips      = I_Whips;
    s.S_Teleports  = I_Teleports;
    s.S_Keys       = I_Keys;
    s.S_WhipPower  = I_WhipPower;
    s.S_Difficulty = I_Difficulty;
    s.S_PX         = I_PX;
    s.S_PY         = I_PY;
    found_to_bytes(I_FoundSet, s.S_FoundSet);
    s.S_MixUp      = MixUp ? 1 : 0;

    if (slots) {
        char msg[40];
        std::snprintf(msg, sizeof msg, "  Saving to file %c...  ", slot);
        draw_string(22, 25, msg, 15, 0);
    } else {
        draw_string(28, 25, "  Saving...  ", 15, 0);
    }
    renderer_present();

    std::string path = save_file(slot);
    bool ok = false;
    if (FILE* f = std::fopen(path.c_str(), "wb")) {
        ok = std::fwrite(&s, sizeof s, 1, f) == 1;
        ok = (std::fclose(f) == 0) && ok;
    }
    if (ok) game_data_flush();
    delay_ms(1000);
    restore_border();
    if (!ok) {
        std::fprintf(stderr, "kroz: cannot write %s\n", path.c_str());
        sound(300); delay_ms(250); nosound();
        flash(14, 25, " Unable to write the SAVE file! ");
        restore_border();
    }
}

void restore_game() {
    const bool slots = naming().slots;
    SDL_Keycode yn = slots ? flash_key(14, 25, " Are you sure you want to RESTORE (Y/N)? ")
                           : flash_key(15, 25, "Are you sure you want to RESTORE (Y/N)?");
    if (yn == SDLK_n || yn == SDLK_ESCAPE) return;

    char slot = 'A';
    if (slots) {
        slot = pick_slot(8, " Pick which letter to RESTORE from: A, B or C?  A  ");
        if (!slot) { restore_border(); return; }
        char msg[40];
        std::snprintf(msg, sizeof msg, "  Restoring from file %c...  ", slot);
        draw_string(20, 25, msg, 15, 0);
    } else {
        draw_string(26, 25, "  Restoring...  ", 15, 0);
    }
    renderer_present();

    SaveType s{};
    bool ok = false;
    if (FILE* f = std::fopen(save_file(slot).c_str(), "rb")) {
        ok = std::fread(&s, sizeof s, 1, f) == 1;
        std::fclose(f);
    }
    // Reject damaged files: a level the game can't load, or off-field position.
    if (ok && (s.S_Level < 1 || s.S_Level > 75 || s.S_PX < X_BOT || s.S_PX > X_TOP ||
               s.S_PY < Y_BOT || s.S_PY > Y_TOP))
        ok = false;

    if (!ok) {
        restore_border();
        sound(300); delay_ms(250); nosound();
        if (slots) {
            char msg[64];
            std::snprintf(msg, sizeof msg, " The SAVE file \"%c\" is not on this disk. ", slot);
            flash(14, 25, msg);
        } else {
            flash(14, 25, "A SAVE FILE does not exist on this disk.");
        }
        restore_border();
        return;
    }

    Level      = s.S_Level;
    Score      = s.S_Score;
    Gems       = s.S_Gems;
    Whips      = s.S_Whips;
    Teleports  = s.S_Teleports;
    Keys       = s.S_Keys;
    WhipPower  = s.S_WhipPower;
    Difficulty = s.S_Difficulty;
    PX         = s.S_PX;
    PY         = s.S_PY;
    found_from_bytes(g_FoundSet, s.S_FoundSet);
    MixUp      = s.S_MixUp != 0;

    I_Score = Score; I_Gems = Gems; I_Whips = Whips; I_Teleports = Teleports;
    I_Keys = Keys; I_WhipPower = WhipPower; I_Difficulty = Difficulty;
    I_PX = PX; I_PY = PY; I_FoundSet = g_FoundSet;
    update_info();
    renderer_present();
    delay_ms(1000);

    reset_level_state();
    next_level();                     // also applies the level's special conditions

    draw_fill_rect(X_BOT, Y_BOT, X_TOP, Y_TOP, 0);
    border();
    display_playfield();
    for (int x = 1; x <= 600; x++) {
        draw_cell(PX, PY, CH_PLAYER, (uint8_t)(rand() % 16), (uint8_t)(rand() % 8));
        sound(x / 2);
        if (x % 20 == 0) renderer_present();
    }
    nosound();
    draw_cell(PX, PY, CH_PLAYER, 14, 0);
    update_info();
    renderer_present();
    clear_keys();
    show_level_start_message(true);
    restore_border();
}
