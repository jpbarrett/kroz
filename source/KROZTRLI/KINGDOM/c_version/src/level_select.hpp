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



// level_select.hpp — choose which Kroz game's levels are played
#pragma once
#include "level_set.hpp"

// The level set currently in use (defaults to Kingdom of Kroz II).
extern const LevelSet* g_level_set;

// All available level sets, in menu order.
int              level_set_count();
const LevelSet*  level_set_at(int index);

// Select by key ("kingdom", "caverns", ...). Returns false if unknown.
bool select_level_set(const char* key);

// Advance to the next level set (wraps around).
void cycle_level_set();

// True if the active set is the given game key.
bool level_set_is(const char* key);

// True for the Super Kroz trilogy (Return, Temple, Final Crusade).
bool level_set_is_super_kroz();
