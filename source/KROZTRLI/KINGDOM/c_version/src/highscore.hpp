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



// highscore.hpp — per-game high-score table (top 15), kept in game_data_dir()
#pragma once

// Port of High_Score(PlayAgain).  Shows the game's table, inserts the current
// Score/Level if it qualifies (asking for a name), and saves the file.
//   play_again = true  (after dying): "Do you want to play another game (Y/N)?"
//                       Y restarts, N quits.
//   play_again = false (after winning): "Press any key to continue.", then the
//                       "You've completed ...!" screen, and the game quits —
//                       as the original did.
void high_score(bool play_again);
