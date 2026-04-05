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



// globals.hpp — all global game state
// Ported from the var sections of KINGDOM1.INC
#pragma once
#include "types.hpp"
#include <cstdint>

// ─── Playfield ──────────────────────────────────────────────────────────────
// PF[x][y]: 1-indexed, x in 1..66, y in 1..25.
// Declare with +1 size so 1-based indexing works directly.
extern uint8_t PF[67][26];

// Level string data: DF[1..75], each a 222-char string
// Stored as a C-string (223 chars with null terminator)
extern char DF[76][223];

// Floor pattern strings: FP[1..23], each 64 chars + null
extern char FP[24][65];

// ─── Creature position arrays (1-indexed, 1..1000) ─────────────────────────
extern uint8_t SX[1001], SY[1001];   // Slow
extern uint8_t MX[1001], MY[1001];   // Medium
extern uint8_t FX[1001], FY[1001];   // Fast
extern uint8_t BX[1301], BY[1301];   // MBlock (bullets)

// ─── Status timers T[1..TMax] ───────────────────────────────────────────────
// T[1]=Slow speed, T[2]=Medium speed, T[3]=Fast speed,
// T[4]=SlowTime, T[5]=Invisible, T[6]=SpeedTime,
// T[7]=Freeze, T[8]=MBlock, T[9]=Statue
extern int T[T_MAX + 1]; // 1-indexed

// ─── Per-object counts ──────────────────────────────────────────────────────
extern int Parsed[TOT_OBJECTS + 1]; // 1-indexed, count of each object type on level

// ─── Player and inventory ───────────────────────────────────────────────────
extern int  Gems, Whips, Teleports, Keys;
extern int  Difficulty, Level;
extern int  PX, PY;          // Player position (1-indexed screen coords)
extern int  PXOld, PYOld;
extern int  WhipPower;
extern int32_t Score;

// ─── Save/restore initial values ────────────────────────────────────────────
extern int32_t I_Score, I_Gems, I_Whips, I_Teleports, I_Keys;
extern int32_t I_WhipPower, I_Difficulty, I_PX, I_PY;
extern FoundSet I_FoundSet;

// ─── Save state ─────────────────────────────────────────────────────────────
extern SaveType  SaveStuff;
extern HSType    HSList[16]; // 1-indexed: [1..15]

// ─── Creature display characters ────────────────────────────────────────────
extern char Slow_ch, Medium_ch, Fast_ch, Tile_ch;
// (Named with _ch suffix to avoid collision with tile ID macros)

// ─── String buffer ──────────────────────────────────────────────────────────
extern char StrVal[224]; // Field = string[222]

// ─── Creature/object counts ─────────────────────────────────────────────────
extern int SNum, MNum, FNum, BNum;  // Active creature counts
extern int GenNum;                  // Generator tile object type
extern int EvapoRate;
extern int GravRate;
extern int GravCounter;
extern int TreeRate;
extern int LavaRate;
extern int GemColor;

// ─── Movement helpers ───────────────────────────────────────────────────────
extern int XDir, YDir;    // Last creature move direction
extern int RX, RY;        // Rock push destination
extern int xl, xr, yl, yr;
extern int BC, BB;        // Border color, border background
extern int SkipTime;

// ─── Creature/timer speeds ──────────────────────────────────────────────────
extern int BTime, STime, MTime, FTime;
extern int GenFactor;

// ─── Floor coloring ─────────────────────────────────────────────────────────
extern int CF1, CF2, BF1, BF2;     // Floor fore/back colors
extern bool FloorPattern;

// ─── Discovery set ──────────────────────────────────────────────────────────
extern FoundSet g_FoundSet;

// ─── Miscellaneous ──────────────────────────────────────────────────────────
extern int Replacement;  // Tile type under the player (e.g. rope)
extern int Bonus;
extern int WhipPowerBonus;

// ─── Boolean game flags ─────────────────────────────────────────────────────
extern bool MixUp;
extern bool Done;
extern bool Restart;
extern bool LavaFlow;
extern bool MagicEWalls;
extern bool HideTrap;
extern bool HideRock;
extern bool HideStairs;
extern bool HideOpenWall;
extern bool HideCreate;
extern bool HideMBlock;
extern bool HideLevel;
extern bool HideGems;
extern bool GravOn;
extern bool Sideways;
extern bool OneMove;
extern bool Color;    // Always true in SDL2 version

// ─── Loop variables (global in Pascal, shared across procedures) ─────────────
extern int loop_var;
extern int width_var;
extern int x_var, y_var, i_var, a_var, b_var;
extern uint8_t xb_var, yb_var;
extern char ch_var;
