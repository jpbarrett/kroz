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



// levels.cpp — level data setup and dispatch
// Ports of KINGDOM2.INC (LevelN functions) and KINGDOM4.INC (Define_Levels / Next_Level)
#include "levels.hpp"
#include "levels_data.hpp"
#include "globals.hpp"
#include "playfield.hpp"
#include "types.hpp"
#include <cstring>

// ─── define_levels ────────────────────────────────────────────────────────────
// Copy pre-extracted DF object-count strings into the DF[] global.
// Port of KINGDOM4.INC Define_Levels.
void define_levels() {
    for (int i = 1; i <= 75; i++)
        memcpy(DF[i], DF_STRINGS[i], 223);
}

// ─── apply_level_flags ───────────────────────────────────────────────────────
// Apply LevelFlagsData[n] to the corresponding globals.
static void apply_level_flags(int n) {
    const LevelFlagsData& f = LEVEL_FLAGS[n];
    LavaFlow     = f.LavaFlow;
    GravOn       = f.GravOn;
    Sideways     = f.Sideways;
    HideGems     = f.HideGems;
    HideStairs   = f.HideStairs;
    HideOpenWall = f.HideOpenWall;
    HideCreate   = f.HideCreate;
    HideRock     = f.HideRock;
    HideMBlock   = f.HideMBlock;
    MagicEWalls  = f.MagicEWalls;
    LavaRate     = f.LavaRate;
    GravRate     = f.GravRate;
    TreeRate     = f.TreeRate;
}

// ─── load_level_fp ────────────────────────────────────────────────────────────
// Copy LEVEL_FP_DATA[n-1] into the FP[] global (1-indexed rows, 0-indexed cols).
static void load_level_fp(int n) {
    for (int row = 1; row <= Y_SIZE; row++)
        memcpy(FP[row], LEVEL_FP_DATA[n - 1][row - 1], X_SIZE);
}

// ─── Hand-authored levels ─────────────────────────────────────────────────────
// Each copies FP data, applies flags, then calls convert_format().
// Fast_ch stays at its default (#234) — all Pascal level procs set Fast:=#234.

void level1() {
    load_level_fp(1);
    apply_level_flags(1);
    convert_format();
}

void level2() {
    load_level_fp(2);
    apply_level_flags(2);
    convert_format();
}

void level4() {
    load_level_fp(4);
    apply_level_flags(4);
    convert_format();
}

void level6() {
    load_level_fp(6);
    apply_level_flags(6);
    convert_format();
}

void level8() {
    load_level_fp(8);
    apply_level_flags(8);
    convert_format();
}

void level10() {
    load_level_fp(10);
    apply_level_flags(10);
    convert_format();
}

void level12() {
    load_level_fp(12);
    apply_level_flags(12);
    convert_format();
}

void level14() {
    load_level_fp(14);
    apply_level_flags(14);
    convert_format();
}

void level16() {
    load_level_fp(16);
    apply_level_flags(16);
    convert_format();
}

void level18() {
    load_level_fp(18);
    apply_level_flags(18);
    convert_format();
}

void level20() {
    load_level_fp(20);
    apply_level_flags(20);
    convert_format();
}

void level22() {
    load_level_fp(22);
    apply_level_flags(22);
    convert_format();
}

void level24() {
    load_level_fp(24);
    apply_level_flags(24);
    convert_format();
}

void level25() {
    load_level_fp(25);
    apply_level_flags(25);
    convert_format();
}

// ─── next_level ───────────────────────────────────────────────────────────────
// Dispatch to the appropriate level function, or create_playfield() for
// procedural (odd/even-not-listed) levels.
// Port of KINGDOM5.INC Next_Level.
void next_level() {
    switch (Level) {
        case  1: level1();  break;
        case  2: level2();  break;
        case  4: level4();  break;
        case  6: level6();  break;
        case  8: level8();  break;
        case 10: level10(); break;
        case 12: level12(); break;
        case 14: level14(); break;
        case 16: level16(); break;
        case 18: level18(); break;
        case 20: level20(); break;
        case 22: level22(); break;
        case 24: level24(); break;
        case 25: level25(); break;
        default: create_playfield(); break;
    }
}
