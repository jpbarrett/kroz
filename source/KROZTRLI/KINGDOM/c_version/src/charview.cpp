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



// charview.cpp — displays all CH_ tile constants with their numeric codes
// Standalone debug tool; depends only on renderer.cpp + SDL2.
// Build target: charview (see CMakeLists.txt)
// Controls: Q / ESC / window-close to quit.

#include <SDL2/SDL.h>
#include <cstdio>
#include "renderer.hpp"
#include "types.hpp"

struct CharEntry {
    const char* name;   // e.g. "CH_PLAYER"
    uint8_t     value;  // CP437 byte
};

// All CH_ constants from types.hpp in declaration order.
static const CharEntry ENTRIES[] = {
    { "CH_NULL",       CH_NULL       },
    { "CH_BLOCK",      CH_BLOCK      },
    { "CH_WHIP",       CH_WHIP       },
    { "CH_STAIRS",     CH_STAIRS     },
    { "CH_CHEST",      CH_CHEST      },
    { "CH_SLOWTIME",   CH_SLOWTIME   },
    { "CH_GEM",        CH_GEM        },
    { "CH_INVISIBLE",  CH_INVISIBLE  },
    { "CH_TELEPORT",   CH_TELEPORT   },
    { "CH_KEY",        CH_KEY        },
    { "CH_DOOR",       CH_DOOR       },
    { "CH_WALL",       CH_WALL       },
    { "CH_SPEEDTIME",  CH_SPEEDTIME  },
    { "CH_TRAP",       CH_TRAP       },
    { "CH_RIVER",      CH_RIVER      },
    { "CH_POWER",      CH_POWER      },
    { "CH_FOREST",     CH_FOREST     },
    { "CH_TREE",       CH_TREE       },
    { "CH_BOMB",       CH_BOMB       },
    { "CH_LAVA",       CH_LAVA       },
    { "CH_PIT",        CH_PIT        },
    { "CH_TOME",       CH_TOME       },
    { "CH_TUNNEL",     CH_TUNNEL     },
    { "CH_FREEZE",     CH_FREEZE     },
    { "CH_NUGGET",     CH_NUGGET     },
    { "CH_QUAKE",      CH_QUAKE      },
    { "CH_IBLOCK",     CH_IBLOCK     },
    { "CH_IWALL",      CH_IWALL      },
    { "CH_IDOOR",      CH_IDOOR      },
    { "CH_STOP",       CH_STOP       },
    { "CH_TRAP2",      CH_TRAP2      },
    { "CH_ZAP",        CH_ZAP        },
    { "CH_CREATE",     CH_CREATE     },
    { "CH_GENERATOR",  CH_GENERATOR  },
    { "CH_TRAP3",      CH_TRAP3      },
    { "CH_MBLOCK",     CH_MBLOCK     },
    { "CH_TRAP4",      CH_TRAP4      },
    { "CH_PLAYER",     CH_PLAYER     },
    { "CH_SHOWGEMS",   CH_SHOWGEMS   },
    { "CH_TABLET",     CH_TABLET     },
    { "CH_ZBLOCK",     CH_ZBLOCK     },
    { "CH_BLOCKSPELL", CH_BLOCKSPELL },
    { "CH_CHANCE",     CH_CHANCE     },
    { "CH_STATUE",     CH_STATUE     },
    { "CH_WALLVANISH", CH_WALLVANISH },
    { "CH_OWALL1",     CH_OWALL1     },
    { "CH_OWALL2",     CH_OWALL2     },
    { "CH_OWALL3",     CH_OWALL3     },
    { "CH_CWALL1",     CH_CWALL1     },
    { "CH_CWALL2",     CH_CWALL2     },
    { "CH_CWALL3",     CH_CWALL3     },
    { "CH_OSPELL1",    CH_OSPELL1    },
    { "CH_OSPELL2",    CH_OSPELL2    },
    { "CH_OSPELL3",    CH_OSPELL3    },
    { "CH_CSPELL1",    CH_CSPELL1    },
    { "CH_CSPELL2",    CH_CSPELL2    },
    { "CH_CSPELL3",    CH_CSPELL3    },
    { "CH_GBLOCK",     CH_GBLOCK     },
    { "CH_ROCK",       CH_ROCK       },
    { "CH_EWALL",      CH_EWALL      },
    { "CH_TRAP5",      CH_TRAP5      },
    { "CH_TBLOCK",     CH_TBLOCK     },
    { "CH_TROCK",      CH_TROCK      },
    { "CH_TGEM",       CH_TGEM       },
    { "CH_TBLIND",     CH_TBLIND     },
    { "CH_TWHIP",      CH_TWHIP      },
    { "CH_TGOLD",      CH_TGOLD      },
    { "CH_TTREE",      CH_TTREE      },
    { "CH_ROPE",       CH_ROPE       },
    { "CH_DROPROPE",   CH_DROPROPE   },
    { "CH_AMULET",     CH_AMULET     },
    { "CH_SHOOTRIGHT", CH_SHOOTRIGHT },
    { "CH_SHOOTLEFT",  CH_SHOOTLEFT  },
    { "CH_MESSAGE",    CH_MESSAGE    },
};
static const int NUM_ENTRIES = (int)(sizeof(ENTRIES) / sizeof(ENTRIES[0]));

// Layout: 3 columns, ROWS_PER_COL rows each (rows 2..24 = 23 usable rows).
static constexpr int ROWS_PER_COL = 23;
// Column x-start positions (1-indexed, each column is 26 chars wide).
static constexpr int COL_X[3] = { 1, 28, 55 };

// Each row: [glyph] [space] [dec 3] [space] [hex 4] [space] [name 13]
// Total = 1+1+3+1+4+1+13 = 24 chars, fits in 26-char column.
static void render_entry(int col, int row, const CharEntry& e)
{
    int x = COL_X[col];
    int y = row + 2;  // row 1 = header, rows 2..24 = entries

    // Glyph in bright white on black; value=0 shown as a dim dot
    uint8_t glyph_ch = (e.value == 0) ? 249 : e.value;  // 249 = '·'
    uint8_t glyph_fg = (e.value == 0) ? 8 : 15;
    draw_cell(x, y, glyph_ch, glyph_fg, 0);

    // Dec + hex + name in cyan on black
    char buf[24];
    snprintf(buf, sizeof(buf), " %3u 0x%02X %-13s", e.value, e.value, e.name + 3); // skip "CH_"
    draw_string(x + 1, y, buf, 11, 0);  // 11 = bright cyan
}

int main(int /*argc*/, char** /*argv*/)
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Kroz charview — CH_ constants",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WIN_W, WIN_H,
        SDL_WINDOW_RESIZABLE
    );
    if (!window) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* sdl_renderer = SDL_CreateRenderer(
        window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );
    if (!sdl_renderer) {
        sdl_renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    SDL_RenderSetLogicalSize(sdl_renderer, WIN_W, WIN_H);

    if (!renderer_init(window, sdl_renderer)) {
        SDL_Log("renderer_init failed");
        SDL_DestroyRenderer(sdl_renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // ── Draw ──────────────────────────────────────────────────────────────────
    renderer_clear();

    // Header
    draw_string(1,  1, "GLYPH DEC  HEX  NAME",          14, 0);  // 14=yellow
    draw_string(28, 1, "GLYPH DEC  HEX  NAME",          14, 0);
    draw_string(55, 1, "GLYPH DEC  HEX  NAME",          14, 0);

    // Footer
    draw_string(1, 25, "Q/ESC: quit", 8, 0);

    // Entries
    for (int i = 0; i < NUM_ENTRIES; i++) {
        int col = i / ROWS_PER_COL;
        int row = i % ROWS_PER_COL;
        if (col > 2) break;  // safety: more than 69 entries would need scrolling
        render_entry(col, row, ENTRIES[i]);
    }

    renderer_present();

    // ── Event loop ────────────────────────────────────────────────────────────
    bool running = true;
    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                running = false;
            } else if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_q || k == SDLK_ESCAPE) {
                    running = false;
                }
            }
        }
        SDL_Delay(16);
    }

    renderer_shutdown();
    SDL_DestroyRenderer(sdl_renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
