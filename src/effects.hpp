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


// effects.hpp — scoring, death, special tile effects, level transition
#pragma once

// Port of KINGDOM1.INC AddScore.
void add_score(int what);

// Port of KINGDOM1.INC Dead. dead_dot = flash player before dying.
void dead(bool dead_dot);

// Port of KINGDOM4.INC Tome_Effects / Tome_Message.
void tome_effects();
void tome_message();

// Port of KINGDOM5.INC Tablet_Message.
void tablet_message(int level);

// Stairs on the game's last level: End_Routine (transport, score tally,
// the game's epilogue) followed by its Won banner. Sets Restart.
void end_routine();

// Level transition animation: clear playfield, load next level, display it.
// Called after going down stairs. Level global must already be updated.
void level_transition();

// Exit the game (port of KINGDOM1.INC Sign_Off).
void sign_off();
