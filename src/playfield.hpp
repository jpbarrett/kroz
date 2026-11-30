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



// playfield.hpp — playfield parsing, creation, and rendering
// Ports of KINGDOM4.INC: Parse_Field, Create_Playfield, Display_Playfield
// and KINGDOM1.INC: Convert_Format
#pragma once

// Convert the current FP[1..23][1..64] byte arrays into PF[x][y] tile IDs.
// Also resets and populates the monster position arrays (SX/SY etc.).
// Port of KINGDOM1.INC Convert_Format.
void convert_format();

// Parse DF[Level] object-count string into Parsed[1..ToTObjects].
// Port of KINGDOM4.INC Parse_Field.
void parse_field();

// Randomly place all objects from Parsed[] onto the playfield.
// Used for procedurally-generated levels (those without hand-authored FP data).
// Port of KINGDOM4.INC Create_Playfield.
void create_playfield();

// Render the entire playfield (PF[2..65][2..24]) to the screen.
// Port of KINGDOM4.INC Display_Playfield.
void display_playfield();

// Draw tile 24, the game's goal item: Kingdom's Tome, Return's Crown,
// Temple's Grail or Crusade's Fountain of Youth.
void draw_goal_item(int x, int y);
