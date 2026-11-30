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



// level_select.cpp — registry of every game's level data.
// This is the only translation unit that includes the generated
// levels_data_<game>.hpp headers, so their tables exist exactly once.
#include "level_select.hpp"
#include "levels_data_kingdom.hpp"
#include "levels_data_caverns.hpp"
#include "levels_data_dungeons.hpp"
#include "levels_data_return.hpp"
#include "levels_data_temple.hpp"
#include "levels_data_crusade.hpp"
#include "levels_data_lost.hpp"
#include "levels_data_lost_demo.hpp"
#include <cstring>

static const LevelSet* const ALL_SETS[] = {
    &levels_kingdom::LEVEL_SET,
    &levels_caverns::LEVEL_SET,
    &levels_dungeons::LEVEL_SET,
    &levels_return::LEVEL_SET,
    &levels_temple::LEVEL_SET,
    &levels_crusade::LEVEL_SET,
    &levels_lost::LEVEL_SET,
    &levels_lost_demo::LEVEL_SET,
};
static constexpr int NUM_SETS = (int)(sizeof(ALL_SETS) / sizeof(ALL_SETS[0]));

const LevelSet* g_level_set = ALL_SETS[0];

int level_set_count() { return NUM_SETS; }

const LevelSet* level_set_at(int index) {
    return (index >= 0 && index < NUM_SETS) ? ALL_SETS[index] : nullptr;
}

bool select_level_set(const char* key) {
    for (const LevelSet* s : ALL_SETS) {
        if (strcmp(s->key, key) == 0) { g_level_set = s; return true; }
    }
    return false;
}

void cycle_level_set() {
    for (int i = 0; i < NUM_SETS; i++) {
        if (ALL_SETS[i] == g_level_set) { g_level_set = ALL_SETS[(i + 1) % NUM_SETS]; return; }
    }
    g_level_set = ALL_SETS[0];
}

bool level_set_is(const char* key) {
    return strcmp(g_level_set->key, key) == 0;
}

bool level_set_is_super_kroz() {
    return level_set_is("return") || level_set_is("temple") || level_set_is("crusade");
}
