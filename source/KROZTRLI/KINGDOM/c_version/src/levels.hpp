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



// levels.hpp — level data setup and dispatch
#pragma once

// Populate DF[] with object-count strings for procedural levels.
// Port of KINGDOM1.INC Define_Levels.
void define_levels();

// Dispatch: call the appropriate LevelN() function for the current Level,
// or create_playfield() for procedural levels.
// Port of KINGDOM5.INC Next_Level.
void next_level();

// Individual hand-authored level setup functions.
// Each copies FP data, calls convert_format(), then sets level-specific flags.
void level1();  void level2();  void level4();  void level6();
void level8();  void level10(); void level12(); void level14();
void level16(); void level18(); void level20(); void level22();
void level24(); void level25();
