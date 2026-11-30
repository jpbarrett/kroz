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



// highscore.cpp — per-game high-score table.
// Port of High_Score in KINGDOM1.INC, CAVERNS1.INC, DUNGEON1.INC, LOST1.LEV
// and RETURN/TEMPLE/CRUSADE.TIT.  The file is the original "file of HSType":
// 15 records of { Name: string[15] (length byte + 15 chars),
// HighScore, HighLevel: longint (little-endian) } = 24 bytes each, so DOS
// high-score files can be dropped into game_data and vice versa.
#include "highscore.hpp"
#include "data_dir.hpp"
#include "level_select.hpp"
#include "globals.hpp"
#include "types.hpp"
#include "ui.hpp"
#include "audio.hpp"
#include "input.hpp"
#include "renderer.hpp"
#include "effects.hpp"
#include <SDL2/SDL.h>
#include <cstdio>
#include <cstring>
#include <string>

namespace {

constexpr int ENTRIES = 15;
constexpr int HS_NAME_LEN = 15;
constexpr int RECORD = 1 + HS_NAME_LEN + 4 + 4;

struct Entry { std::string name; int32_t score = 0, level = 0; };
struct Default { const char* name; int32_t score, level; };

struct Table {
    const char* key;
    const char* file;
    int title_x; const char* title;
    int score_hdr_x;               // "HIGH SCORE" column header
    int prompt_x;                  // "Enter your name..." prompt
    const char* filler;            // name for the remaining default rows
    Default top[5]; int ntop;
    const char* done_msg;          // after winning, at (1,2)
    int quit_title_x;              // after declining to play again, at (x,2)
};

const Table TABLES[] = {
    {"kingdom", "KINGDOM2.HS", 25, "KINGDOM OF KROZ II", 34, 16, "Adventurer",
     {{"Scott Miller", 13640, 16}, {"I. Jones", 8574, 14}, {"Terry Nagy", 6995, 11},
      {"Cmdr. Keen", 3501, 8}, {"Banzai Boyd", 1228, 5}}, 5,
     "You've completed KINGDOM OF KROZ II!", 17},
    {"caverns", "CAVERNS2.HS", 25, "CAVERNS OF KROZ II", 34, 16, "Adventurer",
     {{"Scott Miller", 13640, 16}, {"I. Jones", 8574, 14}, {"J. Picard", 6995, 11},
      {"Neil Peart", 3501, 8}, {"Peerless Pat", 1228, 5}}, 5,
     "You've completed CAVERNS OF KROZ II!", 17},
    {"dungeons", "DUNGEON2.HS", 25, "DUNGEONS OF KROZ II", 34, 16, "Adventurer",
     {{"Scott Miller", 13640, 16}, {"Indy J.", 8574, 14}, {"J. T. Kirk", 6995, 11},
      {"Neil Peart", 3501, 8}, {"Ttocs Rellim", 1228, 5}}, 5,
     "You've completed DUNGEONS OF KROZ II!", 17},
    {"lost", "LOST.HS", 21, "THE LOST ADVENTURES OF KROZ", 34, 16, "Lost Adventurer",
     {{"Scott Miller", 26991, 31}, {"Mom Miller", 21862, 27}, {"J. T. Kirk", 12028, 20},
      {"Clifton Karnes", 8936, 14}, {"Indy Jones", 90, 1}}, 5,
     "You've completed THE LOST ADVENTURES OF KROZ!", 17},
    // The ADVKROZ build used LOST.HS too; it gets its own table here (its
    // levels differ), as its save files do.
    {"lost_demo", "LOSTD.HS", 21, "THE LOST ADVENTURES OF KROZ", 34, 16, "Lost Adventurer",
     {{"Scott Miller", 26991, 31}, {"Mom Miller", 21862, 27}, {"J. T. Kirk", 12028, 20},
      {"Clifton Karnes", 8936, 14}, {"Indy Jones", 90, 1}}, 5,
     "You've completed THE LOST ADVENTURES OF KROZ!", 17},
    {"return", "RETURN.HS", 28, "RETURN TO KROZ", 33, 15, "-----",
     {{"Scott Miller", 10963, 11}, {"I. Jones", 4281, 5}}, 2,
     "Congratulations for completing RETURN TO KROZ!", 16},
    {"temple", "TEMPLE.HS", 28, "TEMPLE OF KROZ", 33, 15, "-----",
     {{"Scott Miller", 9963, 9}, {"Terry Nagy", 5842, 6}}, 2,
     "Congratulations for completing TEMPLE OF KROZ!", 16},
    {"crusade", "CRUSADE.HS", 22, "THE FINAL CRUSADE OF KROZ", 33, 15, "-----",
     {{"Scott Miller", 8602, 7}, {"J. T. Kirk", 4017, 4}}, 2,
     "You've completed THE FINAL CRUSADE OF KROZ!", 17},
};

const Table& table() {
    for (const Table& t : TABLES)
        if (level_set_is(t.key)) return t;
    return TABLES[0];
}

void defaults(const Table& t, Entry list[ENTRIES]) {
    for (int i = 0; i < ENTRIES; i++) {
        if (i < t.ntop) list[i] = {t.top[i].name, t.top[i].score, t.top[i].level};
        else            list[i] = {t.filler, 0, 0};
    }
}

int32_t get32(const unsigned char* p) {
    return (int32_t)((uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24);
}
void put32(unsigned char* p, int32_t v) {
    uint32_t u = (uint32_t)v;
    p[0] = u & 0xFF; p[1] = (u >> 8) & 0xFF; p[2] = (u >> 16) & 0xFF; p[3] = u >> 24;
}

bool load(const std::string& path, Entry list[ENTRIES]) {
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    unsigned char rec[RECORD];
    bool ok = true;
    for (int i = 0; i < ENTRIES && ok; i++) {
        ok = std::fread(rec, RECORD, 1, f) == 1;
        if (!ok) break;
        int len = rec[0] > HS_NAME_LEN ? HS_NAME_LEN : rec[0];
        list[i].name.assign((const char*)rec + 1, (size_t)len);
        list[i].score = get32(rec + 1 + HS_NAME_LEN);
        list[i].level = get32(rec + 1 + HS_NAME_LEN + 4);
    }
    std::fclose(f);
    return ok;
}

bool save(const std::string& path, const Entry list[ENTRIES]) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) {
        std::fprintf(stderr, "kroz: cannot write %s\n", path.c_str());
        return false;
    }
    bool ok = true;
    for (int i = 0; i < ENTRIES; i++) {
        unsigned char rec[RECORD] = {};
        size_t len = list[i].name.size() > (size_t)HS_NAME_LEN ? (size_t)HS_NAME_LEN : list[i].name.size();
        rec[0] = (unsigned char)len;
        std::memcpy(rec + 1, list[i].name.data(), len);
        put32(rec + 1 + HS_NAME_LEN, list[i].score);
        put32(rec + 1 + HS_NAME_LEN + 4, list[i].level);
        ok = ok && std::fwrite(rec, RECORD, 1, f) == 1;
    }
    ok = (std::fclose(f) == 0) && ok;
    if (ok) game_data_flush();
    return ok;
}

void draw_row(int i, const Entry& e) {
    uint8_t fg = (i % 2 == 0) ? 12 : 13;           // odd(x) -> 12 (1-based)
    char buf[24];
    int y = i + 7;
    std::snprintf(buf, sizeof buf, "%2d", i + 1);
    draw_string(13, y, buf, fg, 0);
    draw_string(16, y, e.name.c_str(), fg, 0);
    std::snprintf(buf, sizeof buf, e.score > 0 ? "%d0" : "%d", e.score);   // scores are /10
    draw_string(36, y, buf, fg, 0);
    std::snprintf(buf, sizeof buf, "%d", e.level);
    draw_string(50, y, buf, fg, 0);
}

// readln into the highlighted field: printable characters, Backspace, Enter.
std::string read_name(int x, int y) {
    std::string name;
    const Uint32 since = SDL_GetTicks();
    clear_keys();
    SDL_StartTextInput();
    bool done = false;
    while (!done) {
        draw_fill_rect(x, y, x + HS_NAME_LEN - 1, y, 4);
        draw_string(x, y, name.c_str(), 15, 4);
        if ((int)name.size() < HS_NAME_LEN)                   // cursor
            draw_cell(x + (int)name.size(), y, (SDL_GetTicks() / 300) % 2 ? '_' : ' ', 15, 4);
        renderer_present();
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) { done = true; break; }
            if (ev.type == SDL_TEXTINPUT && SDL_TICKS_PASSED(ev.text.timestamp, since)) {
                for (const char* p = ev.text.text; *p; p++)
                    if (*p >= 32 && *p < 127 && (int)name.size() < HS_NAME_LEN) name += *p;
            } else if (ev.type == SDL_KEYDOWN && SDL_TICKS_PASSED(ev.key.timestamp, since)) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { done = true; break; }
                if (k == SDLK_BACKSPACE && !name.empty()) name.pop_back();
            }
        }
        SDL_Delay(15);
    }
    SDL_StopTextInput();
    draw_fill_rect(x, y, x + HS_NAME_LEN - 1, y, 4);
    draw_string(x, y, name.c_str(), 15, 4);
    renderer_present();
    return name;
}

} // namespace

void high_score(bool play_again) {
    const Table& t = table();
    const std::string path = game_data_path(t.file);

    clear_keys();
    draw_fill_rect(2, 2, 65, 24, 0);

    Entry list[ENTRIES];
    if (!load(path, list)) {               // missing or short file: start fresh
        defaults(t, list);
        save(path, list);
    }

    draw_string(t.title_x, 3, t.title, 9, 0);
    draw_string(16, 5, "NAME", 11, 0);
    draw_string(t.score_hdr_x, 5, "HIGH SCORE", 11, 0);
    draw_string(49, 5, "LEVEL", 11, 0);

    // First place the score beats (ties go below, as in the original).
    int place = -1;
    for (int i = 0; i < ENTRIES; i++)
        if (Score > list[i].score) { place = i; break; }
    if (place >= 0) {
        for (int i = ENTRIES - 1; i > place; i--) list[i] = list[i - 1];
        list[place] = {"", Score, Level};
    }
    for (int i = 0; i < ENTRIES; i++) draw_row(i, list[i]);
    renderer_present();

    if (place >= 0) {
        draw_fill_rect(16, place + 7, 16 + HS_NAME_LEN - 1, place + 7, 4);
        draw_string(t.prompt_x, 23, "Enter your name then press <enter>.", 4, 7);
        list[place].name = read_name(16, place + 7);
        save(path, list);
        draw_fill_rect(t.prompt_x, 23, t.prompt_x + 34, 23, 0);
    }

    bool again = false;
    if (play_again) {
        SDL_Keycode k = flash_key(14, 25, "Do you want to play another game (Y/N)?");
        again = (k != SDLK_n && k != SDLK_ESCAPE);
    } else {
        flash(21, 25, "Press any key to continue.");
        clear_keys();
    }

    if (again) { Restart = true; return; }

    // Final screen, then quit (the original returned to DOS via Sign_Off).
    renderer_clear();
    draw_fill_rect(1, 1, 80, 25, 0);
    if (!play_again) draw_string(1, 2, t.done_msg, 15, 0);
    else             draw_string(t.quit_title_x, 2, t.title, 15, 0);
    draw_string(1, 4, "Press any key to exit.", 7, 0);
    renderer_present();
    wait_raw_key();
    sign_off();
}
