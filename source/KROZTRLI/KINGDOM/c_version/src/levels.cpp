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



// levels.cpp — level data setup and dispatch for the selected game.
// Ports of each game's Define_Levels / Next_Level / LevelN procedures, driven
// by the active LevelSet (see level_select.hpp).
#include "levels.hpp"
#include "level_select.hpp"
#include "globals.hpp"
#include "playfield.hpp"
#include "types.hpp"
#include <cstring>

// ─── define_levels ────────────────────────────────────────────────────────────
// Copy the active game's DF object-count strings into the DF[] global.
// Levels beyond the game's last level (reachable via MixUp) get empty strings,
// as the uninitialised Pascal DF[] entries were.
void define_levels() {
    const LevelSet& s = *g_level_set;
    for (int i = 1; i <= 75; i++) {
        if (i <= s.num_levels) memcpy(DF[i], s.df[i], LS_DF_LEN + 1);
        else { memset(DF[i], ' ', LS_DF_LEN); DF[i][LS_DF_LEN] = '\0'; }
    }
}

// ─── apply_level_flags ───────────────────────────────────────────────────────
// Hand-authored levels: apply every setting from the LevelN procedure.
static void apply_all_flags(const VariantLevelFlags& f) {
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
    HideTrap     = f.HideTrap;
    HideLevel    = f.HideLevel;
    LavaRate     = f.LavaRate;
    GravRate     = f.GravRate;
    TreeRate     = f.TreeRate;
}

// Procedural levels: apply only what the game's special conditions set.
static void apply_special_flags(const VariantLevelFlags& f) {
    if (f.LavaFlow)     LavaFlow     = true;
    if (f.GravOn)       GravOn       = true;
    if (f.Sideways)     Sideways     = true;
    if (f.HideGems)     HideGems     = true;
    if (f.HideStairs)   HideStairs   = true;
    if (f.HideOpenWall) HideOpenWall = true;
    if (f.HideCreate)   HideCreate   = true;
    if (f.HideRock)     HideRock     = true;
    if (f.HideMBlock)   HideMBlock   = true;
    if (f.MagicEWalls)  MagicEWalls  = true;
    if (f.HideTrap)     HideTrap     = true;
    if (f.HideLevel)    HideLevel    = true;
    if (f.LavaRate != 0)   LavaRate = f.LavaRate;
    if (f.GravRate != 20)  GravRate = f.GravRate;
    if (f.TreeRate != -1)  TreeRate = f.TreeRate;
}

// Settings that are "keep current unless set" in every game.
static void apply_common(const VariantLevelFlags& f) {
    if (f.EvapoRate >= 0) EvapoRate = f.EvapoRate;
    if (f.SlowCh)   Slow_ch   = (char)f.SlowCh;
    if (f.MediumCh) Medium_ch = (char)f.MediumCh;
    if (f.FastCh)   Fast_ch   = (char)f.FastCh;
    if (f.FloorPattern) {                         // MakeFloor(...)
        Tile_ch = (char)f.FloorTile;
        CF1 = f.CF1; CF2 = f.CF2; BF1 = f.BF1; BF2 = f.BF2;
        FloorPattern = true;
    }
    if (f.FoundAdd >= 0) found_add(g_FoundSet, f.FoundAdd);
    for (int i = 0; i <= T_MAX && i < 10; i++)
        if (f.T[i] != T_KEEP) T[i] = f.T[i];
}

// ─── load_level ───────────────────────────────────────────────────────────────
// Copy the level's FP rows into FP[] (1-indexed rows, 0-indexed cols),
// run convert_format(), then apply the level's settings.
static void load_level(int n) {
    const LevelSet& s = *g_level_set;
    for (int row = 1; row <= Y_SIZE; row++) {
        memcpy(FP[row], s.fp[n - 1][row - 1], X_SIZE);
        FP[row][X_SIZE] = '\0';
    }
    convert_format();
    apply_all_flags(s.flags[n]);
    apply_common(s.flags[n]);
}

// ─── next_level ───────────────────────────────────────────────────────────────
// Load a hand-authored level, or create_playfield() for procedural levels,
// then apply that level's special conditions.
// Port of each game's Next_Level (plus its post-load "special conditions").
void next_level() {
    const LevelSet& s = *g_level_set;
    bool in_range = Level >= 1 && Level <= s.num_levels;
    if (in_range && s.has_fp[Level]) {
        load_level(Level);
        return;
    }
    create_playfield();
    if (in_range && s.flags[Level].Special) {
        apply_special_flags(s.flags[Level]);
        apply_common(s.flags[Level]);
    }
}
