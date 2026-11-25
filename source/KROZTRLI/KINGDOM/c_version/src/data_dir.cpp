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



// data_dir.cpp — locate (and create) the game_data directory
#include "data_dir.hpp"
#include <SDL2/SDL.h>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <system_error>

namespace fs = std::filesystem;

static std::string resolve() {
    if (const char* env = std::getenv("KROZ_DATA_DIR"); env && *env)
        return env;

    fs::path base;
    if (char* p = SDL_GetBasePath()) { base = p; SDL_free(p); }
    else base = fs::current_path();

    std::error_code ec;
    fs::path installed = base / ".." / "game_data";       // <prefix>/bin/kroz
    if (fs::is_directory(installed, ec))
        return fs::weakly_canonical(installed, ec).string();
    return (base / "game_data").string();                   // build tree
}

const std::string& game_data_dir() {
    static const std::string dir = [] {
        std::string d = resolve();
        std::error_code ec;
        fs::create_directories(d, ec);
        if (ec)
            std::fprintf(stderr, "kroz: cannot create game data directory %s: %s\n",
                         d.c_str(), ec.message().c_str());
        if (!d.empty() && d.back() != '/') d += '/';
        return d;
    }();
    return dir;
}

std::string game_data_path(const std::string& file) {
    return game_data_dir() + file;
}
