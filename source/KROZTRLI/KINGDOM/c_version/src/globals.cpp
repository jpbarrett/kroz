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



// globals.cpp — definitions of all global game state
#include "globals.hpp"
#include <cstring>

uint8_t PF[67][26]        = {};
char    DF[76][223]       = {};
char    FP[24][65]        = {};

uint8_t SX[1001] = {}, SY[1001] = {};
uint8_t MX[1001] = {}, MY[1001] = {};
uint8_t FX[1001] = {}, FY[1001] = {};
uint8_t BX[1301] = {}, BY[1301] = {};

int T[T_MAX + 1] = {};
int Parsed[TOT_OBJECTS + 1] = {};

int     Gems = 0, Whips = 0, Teleports = 0, Keys = 0;
int     Difficulty = 8, Level = 1;
int     PX = 0, PY = 0;
int     PXOld = 0, PYOld = 0;
int     WhipPower = 2;
int32_t Score = 0;

int32_t I_Score = 0, I_Gems = 0, I_Whips = 0, I_Teleports = 0, I_Keys = 0;
int32_t I_WhipPower = 2, I_Difficulty = 8, I_PX = 0, I_PY = 0;
FoundSet I_FoundSet;

SaveType SaveStuff = {};
HSType   HSList[16] = {};

char Slow_ch   = (char)142;  // Ä (CP437)
char Medium_ch = (char)153;  // Ö (CP437)
char Fast_ch   = (char)234;  // Ω (CP437)
char Tile_ch   = ' ';

char StrVal[224] = {};

int SNum = 0, MNum = 0, FNum = 0, BNum = 0;
int GenNum = 0;
int EvapoRate = 0;
int GravRate  = 0;
int GravCounter = 0;
int TreeRate  = -1;
int LavaRate  = 0;
int GemColor  = 9;

int XDir = 0, YDir = 0;
int RX = 0, RY = 0;
int xl = 0, xr = 0, yl = 0, yr = 0;
int BC = 15, BB = 1;
int SkipTime = 0;

int BTime = 6, STime = 5, MTime = 6, FTime = 7;
int GenFactor = 28;

int  CF1 = 0, CF2 = 0, BF1 = 0, BF2 = 0;
bool FloorPattern = false;

FoundSet g_FoundSet;

int  Replacement = 0;
int  Bonus = 0;
int  WhipPowerBonus = 0;

bool MixUp      = false;
bool Done       = false;
bool Restart    = false;
bool LavaFlow   = false;
bool MagicEWalls = false;
bool HideTrap   = false;
bool HideRock   = false;
bool HideStairs = false;
bool HideOpenWall = false;
bool HideCreate = false;
bool HideMBlock = false;
bool HideLevel  = false;
bool HideGems   = false;
bool GravOn     = false;
bool Sideways   = false;
bool OneMove    = false;
bool Color      = true;   // Always color in SDL2 port

int  loop_var = 0;
int  width_var = 0;
int  x_var = 0, y_var = 0, i_var = 0, a_var = 0, b_var = 0;
uint8_t xb_var = 0, yb_var = 0;
char ch_var = 0;
