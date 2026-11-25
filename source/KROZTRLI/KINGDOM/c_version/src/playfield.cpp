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



// playfield.cpp — playfield parsing, creation, and rendering
#include "playfield.hpp"
#include "globals.hpp"
#include "renderer.hpp"
#include "types.hpp"
#include "level_select.hpp"
#include "audio.hpp"
#include <cstring>
#include <cstdlib>  // rand()
#include <cctype>   // toupper

// ─── convert_format ──────────────────────────────────────────────────────────
// Resets PF and all creature arrays, then parses FP[1..23][0..63] into PF[][].
// Uses the active game's Convert_Format lookup table (level_select.hpp).
// Port of KINGDOM1.INC Convert_Format.
void convert_format() {
    SNum = 0; MNum = 0; FNum = 0; BNum = 0;
    GenNum = 0;
    T[9] = -1;
    LavaFlow  = false;
    TreeRate  = 0;
    GravCounter = 0;
    GravOn    = false;

    // Clear playfield
    for (int x = 1; x <= 66; x++)
        for (int y = 1; y <= 25; y++)
            PF[x][y] = 0;

    // Reset creature arrays
    for (int i = 1; i <= 999; i++) {
        SX[i] = 0; SY[i] = 0;
        MX[i] = 0; MY[i] = 0;
        FX[i] = 0; FY[i] = 0;
    }
    for (int i = 1; i <= 1300; i++) { BX[i] = 0; BY[i] = 0; }

    // New gem colour each level
    do { GemColor = rand() % 15 + 1; } while (GemColor == 8);

    // Parse FP into PF using the lookup table
    for (int yloop = 1; yloop <= Y_SIZE; yloop++) {
        for (int xloop = 1; xloop <= X_SIZE; xloop++) {
            uint8_t ch = (uint8_t)FP[yloop][xloop - 1];  // FP is 0-indexed in C++
            uint8_t tile = g_level_set->convert_table[ch];

            PF[xloop + 1][yloop + 1] = tile;

            // Side effects for specific tile types
            switch (tile) {
                case 1:  // Slow monster
                    SNum++; SX[SNum] = (uint8_t)(xloop + 1); SY[SNum] = (uint8_t)(yloop + 1);
                    break;
                case 2:  // Medium monster
                    MNum++; MX[MNum] = (uint8_t)(xloop + 1); MY[MNum] = (uint8_t)(yloop + 1);
                    break;
                case 3:  // Fast monster
                    FNum++; FX[FNum] = (uint8_t)(xloop + 1); FY[FNum] = (uint8_t)(yloop + 1);
                    break;
                case 36: // Generator
                    GenNum++;
                    break;
                case 38: // MBlock
                    BNum++; BX[BNum] = (uint8_t)(xloop + 1); BY[BNum] = (uint8_t)(yloop + 1);
                    break;
                case 40: // Player
                    PX = xloop + 1; PY = yloop + 1;
                    break;
                case 46: // Statue
                    T[9] = 32000;
                    break;
                default:
                    break;
            }
        }
    }
}

// ─── parse_field ─────────────────────────────────────────────────────────────
// Parses DF[Level] string into Parsed[1..ToTObjects] counts.
// Port of KINGDOM4.INC Parse_Field.
void parse_field() {
    const char* df = DF[Level];
    // DF entries hold at most 222 chars (74 fields) but TOT_OBJECTS is 83.
    // Pascal's copy() past the end of the string returns '' (val -> 0), so
    // never read beyond the string; doing so would pick up the next level's
    // DF row and could overfill the playfield (infinite placement loop).
    const int len = (int)strnlen(df, sizeof DF[0] - 1);
    int slot    = 0;   // index into df (0-based, Pascal was 1-based with Slot+=3)
    int counter = 1;

    while (counter <= TOT_OBJECTS) {
        // Each field is 3 chars; leading spaces are stripped
        char fetch[4] = {
            slot     < len ? df[slot]     : '\0',
            slot + 1 < len ? df[slot + 1] : '\0',
            slot + 2 < len ? df[slot + 2] : '\0',
            '\0'};
        slot += 3;

        // Strip leading spaces (Pascal: if Fetch[1]=' ' then Fetch:=Fetch[2]+Fetch[3])
        const char* p = fetch;
        while (*p == ' ' && *(p+1)) p++;

        int val = 0;
        // val() equivalent: parse the non-space portion
        while (*p && *p != ' ') {
            if (*p >= '0' && *p <= '9')
                val = val * 10 + (*p - '0');
            p++;
        }
        Parsed[counter] = val;
        counter++;
    }
}

// ─── create_playfield ────────────────────────────────────────────────────────
// Randomly places all objects from Parsed[] onto the playfield.
// Port of KINGDOM4.INC Create_Playfield.
void create_playfield() {
    SNum = 0; MNum = 0; FNum = 0; BNum = 0; GenNum = 0;
    LavaFlow = false;
    T[9] = -1;

    for (int i = 1; i <= 999; i++) {
        SX[i]=0; SY[i]=0; MX[i]=0; MY[i]=0; FX[i]=0; FY[i]=0;
    }
    for (int i = 1; i <= 1300; i++) { BX[i]=0; BY[i]=0; }

    do { GemColor = rand() % 15 + 1; } while (GemColor == 8);

    // Clear playfield, place player
    for (int x = X_BOT; x <= X_TOP; x++)
        for (int y = Y_BOT; y <= Y_TOP; y++)
            PF[x][y] = 0;
    PF[PX][PY] = 40;

    parse_field();

    for (int obj = 1; obj <= TOT_OBJECTS; obj++) {
        if (Parsed[obj] <= 0) continue;
        for (int loop = 0; loop < Parsed[obj]; loop++) {
            // Find random empty cell
            int xspot, yspot;
            do {
                xspot = rand() % X_SIZE + X_BOT;
                yspot = rand() % Y_SIZE + Y_BOT;
            } while (PF[xspot][yspot] != 0);

            PF[xspot][yspot] = (uint8_t)obj;

            switch (obj) {
                case 1:  SNum++; SX[SNum]=(uint8_t)xspot; SY[SNum]=(uint8_t)yspot; break;
                case 2:  MNum++; MX[MNum]=(uint8_t)xspot; MY[MNum]=(uint8_t)yspot; break;
                case 3:  FNum++; FX[FNum]=(uint8_t)xspot; FY[FNum]=(uint8_t)yspot; break;
                case 36: GenNum++; break;
                case 38: BNum++; BX[BNum]=(uint8_t)xspot; BY[BNum]=(uint8_t)yspot; break;
                case 46: T[9] = 32000; break;
                default: break;
            }
        }
    }
}

// ─── draw_goal_item ──────────────────────────────────────────────────────────
// Kingdom: Tome col(31,31) bak(5) • Return/Temple: Crown/Grail col(15,15)
// • Crusade: Youth col(15,15) bak(4,0)  (each game's Display_Playfield).
void draw_goal_item(int x, int y) {
    if (level_set_is("return") || level_set_is("temple"))
        draw_cell(x, y, CH_CROWN, 15, 0);
    else if (level_set_is("crusade"))
        draw_cell(x, y, CH_YOUTH, 15, 4);
    else
        draw_cell(x, y, CH_TOME, 15, 5);
}

// ─── display_playfield ───────────────────────────────────────────────────────
// Renders the visible playfield (PF[X_BOT..X_TOP][Y_BOT..Y_TOP]) to screen.
// Port of KINGDOM4.INC Display_Playfield (lines 242-341).
void display_playfield() {
    for (int x = X_BOT; x <= X_TOP; x++) {
        for (int y = Y_BOT; y <= Y_TOP; y++) {
            if (PF[x][y] == 0 && !FloorPattern) {
                draw_cell(x, y, ' ', 0, 0);
                continue;
            }
            if (HideLevel) continue;

            uint8_t tile = PF[x][y];

            switch (tile) {
                case 0:   // Floor (only drawn when FloorPattern)
                    draw_cell(x, y, (uint8_t)Tile_ch, (uint8_t)CF1, (uint8_t)BF1);
                    break;
                case 1:   // Slow monster
                    draw_cell(x, y, (uint8_t)Slow_ch, 12, 0);  break;
                case 2:   // Medium monster
                    draw_cell(x, y, (uint8_t)Medium_ch, 10, 0); break;
                case 3:   // Fast monster
                    draw_cell(x, y, (uint8_t)Fast_ch, 9, 0);   break;
                case 4:   // Block
                    if (Level != 71) draw_cell(x, y, CH_BLOCK, 6, 0);
                    break;
                case 5:   // Whip
                    draw_cell(x, y, CH_WHIP, 15, 0);  break;
                case 6:   // Stairs
                    if (!HideStairs) draw_cell(x, y, CH_STAIRS, 15, 7); // inverted
                    break;
                case 7:   // Chest (random flash)
                    if (rand() % 20 == 0) draw_cell(x, y, CH_CHANCE, 15, 0);
                    else draw_cell(x, y, CH_CHEST, 14, 4);
                    break;
                case 8:   // SlowTime
                    if (rand() % 35 == 0) draw_cell(x, y, CH_CHANCE, 15, 0);
                    else draw_cell(x, y, CH_SLOWTIME, 11, 0);
                    break;
                case 9:   // Gem
                    if (!HideGems) draw_cell(x, y, CH_GEM, (uint8_t)GemColor, 0);
                    break;
                case 10:  // Invisible
                    draw_cell(x, y, CH_INVISIBLE, 2, 0);  break;
                case 11:  // Teleport scroll
                    draw_cell(x, y, CH_TELEPORT, 13, 0);  break;
                case 12:  // Key
                    if (rand() % 25 == 0) draw_cell(x, y, CH_CHANCE, 15, 0);
                    else draw_cell(x, y, CH_KEY, 12, 15);
                    break;
                case 13:  // Door
                    draw_cell(x, y, CH_DOOR, 3, 5);  break;
                case 14:  // Wall
                    draw_cell(x, y, CH_WALL, 6, 0);   break;
                case 15:  // SpeedTime
                    if (rand() % 10 == 0) draw_cell(x, y, CH_CHANCE, 15, 0);
                    else draw_cell(x, y, CH_SPEEDTIME, 11, 0);
                    break;
                case 16:  // Trap
                    if (!HideTrap) {
                        // Super Kroz disguises a trap as "?" 1 time in 120.
                        if (level_set_is_super_kroz() && rand() % 120 == 0)
                            draw_cell(x, y, CH_CHANCE, 15, 0);
                        else
                            draw_cell(x, y, CH_TRAP, 7, 0);
                    }
                    break;
                case 17:  // River — Level 56 shows as lava
                    if (Level == 56) draw_cell(x, y, CH_LAVA, 12, 4);
                    else             draw_cell(x, y, CH_RIVER, 9, 1);
                    break;
                case 18:  // Power ring
                    if (rand() % 15 == 0) draw_cell(x, y, CH_CHANCE, 15, 0);
                    else draw_cell(x, y, CH_POWER, 15, 0);
                    break;
                case 19:  // Forest
                    draw_cell(x, y, CH_FOREST, 2, 0);  break;
                case 20: case 252: // Tree
                    draw_cell(x, y, CH_TREE, 6, 2);    break;
                case 21:  // Bomb
                    if (rand() % 40 == 0) draw_cell(x, y, CH_CHANCE, 15, 0);
                    else draw_cell(x, y, CH_BOMB, 15, 0);
                    break;
                case 22:  // Lava
                    draw_cell(x, y, CH_LAVA, 12, 4);   break;
                case 23:  // Pit
                    draw_cell(x, y, CH_PIT, 7, 0);     break;
                case 24:  // Tome / Crown / Grail / Fountain of Youth
                    draw_goal_item(x, y);              break;
                case 25:  // Tunnel
                    draw_cell(x, y, CH_TUNNEL, 15, 0); break;
                case 26:  // Freeze
                    draw_cell(x, y, CH_FREEZE, 11, 0); break;
                case 27:  // Nugget
                    draw_cell(x, y, CH_NUGGET, 14, 0); break;
                case 28:  // Quake
                    if (rand() % 15 == 0) draw_cell(x, y, CH_CHANCE, 15, 0);
                    break;
                case 29: case 30: case 31:  // Invisible obstacles (IBlock, IWall, IDoor)
                    break;  // intentionally blank
                case 32:  // Stop
                    break;
                case 34:  // Zap
                    draw_cell(x, y, CH_ZAP, 12, 0);   break;
                case 35:  // Create
                    if (!HideCreate) draw_cell(x, y, CH_CHANCE, 15, 0);
                    break;
                case 36:  // Generator
                    draw_cell(x, y, CH_GENERATOR, 14, 6); break;
                case 38:  // MBlock
                    if (!HideMBlock) draw_cell(x, y, CH_MBLOCK, 6, 0);
                    break;
                case 33: case 37: case 39: case 67:  // Trap2/3/4/5
                    break;
                case 40: {// Player position placeholder — draw stairs (inverted) during Display
                    draw_cell(x, y, CH_STAIRS, 15, 7);
                    break;
                }
                case 41:  // ShowGems
                    break;
                case 42:  // Tablet
                    draw_cell(x, y, CH_TABLET, 9, 0);  break;
                case 43:  // ZBlock
                    draw_cell(x, y, CH_ZBLOCK, 6, 0);  break;
                case 44:  // BlockSpell
                    break;
                case 45:  // Chance
                    draw_cell(x, y, CH_CHANCE, 15, 0); break;
                case 46:  // Statue
                    draw_cell(x, y, CH_STATUE, 15, 6); break;
                case 47:  // WallVanish
                    if (rand() % 20 == 0) draw_cell(x, y, CH_CHANCE, 15, 0);
                    break;
                case 48: draw_cell(x, y, 'K', 14, 0); break;
                case 49: draw_cell(x, y, 'R', 14, 0); break;
                case 50: draw_cell(x, y, 'O', 14, 0); break;
                case 51: draw_cell(x, y, 'Z', 14, 0); break;
                case 52: case 53:  // OWall1, OWall2
                    draw_cell(x, y, CH_OWALL1, 6, 0);  break;
                case 54:           // OWall3 (grey)
                    draw_cell(x, y, CH_OWALL3, 7, 0);  break;
                case 55: case 56: case 57:  // CWall1-3 (invisible)
                    break;
                case 58: case 59: case 60:  // OSpell1-3
                    if (!HideOpenWall) draw_cell(x, y, CH_OSPELL1, 11, 0);
                    break;
                case 61: case 62: case 63:  // CSpell1-3
                    break;
                case 64:  // GBlock
                    draw_cell(x, y, CH_GBLOCK, 7, 0);  break;
                case 65:  // Rock
                    if (!HideRock) draw_cell(x, y, CH_ROCK, 7, 0);
                    break;
                case 66:  // EWall (electrified)
                    draw_cell(x, y, CH_EWALL, 12, 4);  break;
                case 68: case 69: case 70: case 71: case 72: case 73: case 74:
                    break;  // Trigger tiles — invisible
                case 75:  // Rope
                    draw_cell(x, y, CH_ROPE, 7, 0);    break;
                case 76: case 77: case 78: case 79: case 80:  // DropRope
                    draw_cell(x, y, CH_DROPROPE, 7, 0); break;
                case 81:  // Amulet
                    draw_cell(x, y, CH_AMULET, 15, 5); break;
                case 82:  // ShootRight
                    draw_cell(x, y, CH_SHOOTRIGHT, 7, 0); break;
                case 83:  // ShootLeft
                    draw_cell(x, y, CH_SHOOTLEFT,  7, 0); break;
                case 224: case 225: case 226: case 227:
                case 228: case 229: case 230: case 231:
                    break;  // Trap6-13 — invisible
                default: {
                    // Letters / punctuation text labels embedded in levels
                    // tile values 85-255 are displayed as uppercase letters/punct
                    // with brown background (col(15,0) bak(6,7) in Pascal)
                    uint8_t ch;
                    if (tile == 222)       // Caverns/Dungeons "!" punctuation tile
                        ch = '!';
                    else if (tile >= 32 && tile < 127)
                        ch = (uint8_t)toupper((char)tile);
                    else
                        ch = tile;  // high-byte chars shown as-is
                    draw_cell(x, y, ch, 15, 6);
                    break;
                }
            }
        }
    }
    FloorPattern = false;
}
