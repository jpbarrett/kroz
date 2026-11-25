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



// player.hpp — player movement and interaction (ports of KINGDOM1.INC / KINGDOM4.INC / KINGDOM5.INC)
#pragma once
#include <cstdint>

// Move player one step (XWay, YWay). human=true for player-initiated move.
// Port of KINGDOM1.INC Go.
void go(int xway, int yway, bool human);

// Push a rock two cells in direction (XWay, YWay). Port of KINGDOM1.INC MoveRock.
void move_rock(int xway, int yway);

// Apply whip-hit effect to tile at (x, y) with display char ch.
// Port of KINGDOM4.INC Hit.
void hit(int x, int y, uint8_t ch);

// Fire a spear rightward / leftward from the player.
// Port of KINGDOM4.INC Shoot_Right / Shoot_Left.
void shoot_right(int xway, int yway, bool human);
void shoot_left(int xway, int yway, bool human);

// Handle player interaction with the tile at (PX+xway, PY+yway).
// Port of KINGDOM5.INC Move.
void game_move(int xway, int yway, bool human);

// Process one player input event (key dispatch).
// Port of KINGDOM.PAS Player_Move.
void player_move();

// Timers and per-level flags reset before a level is loaded (stairs, restore).
void reset_level_state();

// Flash shown when a level begins: after the stairs, or after a restore.
void show_level_start_message(bool restored);
