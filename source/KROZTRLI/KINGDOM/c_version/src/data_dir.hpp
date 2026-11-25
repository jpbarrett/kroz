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



// data_dir.hpp — where the game writes its files (save games, high scores)
#pragma once
#include <string>

// Directory for files the game writes, with a trailing '/':
//   1. $KROZ_DATA_DIR, if set;
//   2. <install prefix>/game_data, found as <exe dir>/../game_data, which
//      `cmake --install` creates next to <prefix>/bin;
//   3. otherwise <exe dir>/game_data (running from the build tree).
// The directory is created if it does not exist.
const std::string& game_data_dir();

// game_data_dir() + file
std::string game_data_path(const std::string& file);

// Web build: game_data lives in the browser's IndexedDB (Emscripten IDBFS),
// so saves and high scores survive a page reload.
//   game_data_init()  - call once at startup, before any game file is read:
//                       mounts /game_data and loads what this browser stored.
//   game_data_flush() - call after writing a file: copies it to IndexedDB.
// If the browser refuses storage (e.g. some private-browsing modes) the files
// stay in memory for the session.  Both are no-ops on the desktop.
void game_data_init();
void game_data_flush();
