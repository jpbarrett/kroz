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



// levels.hpp — level data setup and dispatch for the selected game
// (see level_select.hpp for choosing the game).
#pragma once

// Populate DF[] with the active game's object-count strings.
// Call again after changing the selected game.
// Port of Define_Levels.
void define_levels();

// Load the current Level: a hand-authored floor plan (FP data ->
// convert_format() -> level flags) or create_playfield() for procedural
// levels, followed by the game's per-level special conditions.
// Port of Next_Level.
void next_level();
