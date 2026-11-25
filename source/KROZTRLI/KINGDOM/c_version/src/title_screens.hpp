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



// title_screens.hpp — the original title sequence: logo splash and main menu
#pragma once
#include <cstdint>

// One run of same-coloured text on a title screen (80x25 text cells).
struct TitleRun {
    uint8_t     x, y, fg, bg;
    bool        random_fg;      // logo: redrawn in a random colour each frame
    const char* text;           // CP437
};

// A full screen: background colour, text runs, and the "Press any key..."
// prompt flashed on row 25 (prompt = nullptr: none).
struct TitlePage {
    uint8_t         bg;
    const TitleRun* runs;
    int             nruns;
    int             prompt_x;
    const char*     prompt;
};

// A menu choice (e.g. "I" = Instructions) and the pages it shows.
struct TitleMenuItem {
    const char*      keys;      // upper-case keys that select it
    const TitlePage* pages;
    int              npages;
};

struct TitleScreens {
    const char*          key;          // level-set key ("kingdom", ...)
    const TitlePage*     logo;         // nullptr: no logo splash (Super Kroz)
    const TitlePage*     menu;
    const TitleMenuItem* items;
    int                  nitems;
    bool                 mixup_key;    // hidden 'R' at the menu = MixUp mode
};

// Logo splash for the selected game (if it has one): the KROZ logo flashes in
// random colours until a key is pressed.  Sets Done if the window is closed.
void title_logo();

// Main menu for the selected game, after the difficulty screen: shows the
// Instructions / Marketing / Story / Original games / About pages on request
// and returns when the player begins.  Any other key begins too; the hidden
// R key also turns on MixUp mode (random levels).  Sets Done on window close.
void title_menu();
