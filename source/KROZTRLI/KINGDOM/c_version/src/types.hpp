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



// types.hpp — constants, tile IDs, and struct definitions
// Ported from KINGDOM1.INC (const and type sections)
#pragma once
#include <cstdint>
#include <bitset>

// ─── Tile display characters (CP437 byte values) ───────────────────────────
// The comment {N} is the level-editor char; the value is the display char.
static constexpr uint8_t CH_NULL       = 0;
static constexpr uint8_t CH_BLOCK      = 178;  // ▓  {X}
static constexpr uint8_t CH_WHIP       = 244;  // ⌠  {W}
static constexpr uint8_t CH_STAIRS     = 240;  // ≡  {L}
static constexpr uint8_t CH_CHEST      = 67;   // C  {C}
static constexpr uint8_t CH_SLOWTIME   = 232;  // Φ  {S}
static constexpr uint8_t CH_GEM        = 4;    // ♦  {+}
static constexpr uint8_t CH_INVISIBLE  = 173;  // ¡  {I}
static constexpr uint8_t CH_TELEPORT   = 24;   // ↑  {T}
static constexpr uint8_t CH_KEY        = 140;  // Í  {K}
static constexpr uint8_t CH_DOOR       = 236;  // ∞  {D}
static constexpr uint8_t CH_WALL       = 219;  // █  {#}
static constexpr uint8_t CH_SPEEDTIME  = 233;  // Θ  {F}
static constexpr uint8_t CH_TRAP       = 249;  // ·  {.}
static constexpr uint8_t CH_RIVER      = 247;  // ≈  {R}
static constexpr uint8_t CH_POWER      = 9;    // ○  {Q}
static constexpr uint8_t CH_FOREST     = 219;  // █  {/}
static constexpr uint8_t CH_TREE       = 5;    // ♣  {\\}
static constexpr uint8_t CH_BOMB       = 157;  // ¥  {B}
static constexpr uint8_t CH_LAVA       = 178;  // ▓  {V}
static constexpr uint8_t CH_PIT        = 176;  // ░  {=}
static constexpr uint8_t CH_TOME       = 12;   // ♀  {A}
static constexpr uint8_t CH_CROWN      = 5;    // ♣  {A} Return: Crown, Temple: Grail
static constexpr uint8_t CH_YOUTH      = 3;    // ♥  {A} Crusade: Fountain of Youth
static constexpr uint8_t CH_TUNNEL     = 239;  // ∩  {U}
static constexpr uint8_t CH_FREEZE     = 159;  // ƒ  {Z}
static constexpr uint8_t CH_NUGGET     = 15;   // ☼  {*}
static constexpr uint8_t CH_QUAKE      = 0;    //    {E}
static constexpr uint8_t CH_IBLOCK     = 30;   // ▲  {;}
static constexpr uint8_t CH_IWALL      = 0;    //    {:}
static constexpr uint8_t CH_IDOOR      = 0;    //    {`}
static constexpr uint8_t CH_STOP       = 0;    //    {-}
static constexpr uint8_t CH_TRAP2      = 0;    //    {@}
static constexpr uint8_t CH_ZAP        = 30;   // ▲  {%}
static constexpr uint8_t CH_CREATE     = 31;   // ▼  {]}
static constexpr uint8_t CH_GENERATOR  = 6;    // ♠  {G}
static constexpr uint8_t CH_TRAP3      = 0;    //    {)}
static constexpr uint8_t CH_MBLOCK     = 178;  // ▓  {M}
static constexpr uint8_t CH_TRAP4      = 0;    //    {(}
static constexpr uint8_t CH_PLAYER     = 2;    // ☻  {P}
static constexpr uint8_t CH_SHOWGEMS   = 0;    //    {&}
static constexpr uint8_t CH_TABLET     = 254;  // ■  {!}
static constexpr uint8_t CH_ZBLOCK     = 178;  // ▓  {O}
static constexpr uint8_t CH_BLOCKSPELL = 0;    //    {H}
static constexpr uint8_t CH_CHANCE     = 63;   // ?  {?}
static constexpr uint8_t CH_STATUE     = 1;    // ☺  {>}
static constexpr uint8_t CH_WALLVANISH = 0;    //    {N}
static constexpr uint8_t CH_OWALL1     = 219;  // █  {4}
static constexpr uint8_t CH_OWALL2     = 219;  // █  {5}
static constexpr uint8_t CH_OWALL3     = 219;  // █  {6}
static constexpr uint8_t CH_CWALL1     = 0;    //    {7}
static constexpr uint8_t CH_CWALL2     = 0;    //    {8}
static constexpr uint8_t CH_CWALL3     = 0;    //    {9}
static constexpr uint8_t CH_OSPELL1    = 127;  // ⌂  {ALT-241}
static constexpr uint8_t CH_OSPELL2    = 127;  // ⌂  {ALT-242}
static constexpr uint8_t CH_OSPELL3    = 127;  // ⌂  {ALT-243}
static constexpr uint8_t CH_CSPELL1    = 0;    //    {ALT-244}
static constexpr uint8_t CH_CSPELL2    = 0;    //    {ALT-245}
static constexpr uint8_t CH_CSPELL3    = 0;    //    {ALT-246}
static constexpr uint8_t CH_GBLOCK     = 178;  // ▓  {Y}
static constexpr uint8_t CH_ROCK       = 79;   // O  {0}
static constexpr uint8_t CH_EWALL      = 88;   // X  {~}
static constexpr uint8_t CH_TRAP5      = 0;    //    { }
static constexpr uint8_t CH_TBLOCK     = 0;    //    {ALT-145}
static constexpr uint8_t CH_TROCK      = 0;    //    {ALT-146}
static constexpr uint8_t CH_TGEM       = 0;    //    {ALT-147}
static constexpr uint8_t CH_TBLIND     = 0;    //    {ALT-148}
static constexpr uint8_t CH_TWHIP      = 0;    //    {ALT-149}
static constexpr uint8_t CH_TGOLD      = 0;    //    {ALT-150}
static constexpr uint8_t CH_TTREE      = 0;    //    {ALT-151}
static constexpr uint8_t CH_ROPE       = 179;  // │  {ALT-179}
static constexpr uint8_t CH_DROPROPE   = 25;   // ↓  {ALT-185}
static constexpr uint8_t CH_AMULET     = 12;   // ♀  {ALT-131}
static constexpr uint8_t CH_SHOOTRIGHT = 26;   // →  {ALT-175}
static constexpr uint8_t CH_SHOOTLEFT  = 27;   // ←  {ALT-174}
static constexpr uint8_t CH_MESSAGE    = 5;    // ♣  {ALT-252}

// ─── Tile type IDs (byte values stored in PF[][]) ──────────────────────────
static constexpr int TILE_NULL       = 0;
static constexpr int TILE_SLOW       = 1;
static constexpr int TILE_MEDIUM     = 2;
static constexpr int TILE_FAST       = 3;
static constexpr int TILE_BLOCK      = 4;
static constexpr int TILE_WHIP       = 5;
static constexpr int TILE_STAIRS     = 6;
static constexpr int TILE_CHEST      = 7;
static constexpr int TILE_SLOWTIME   = 8;
static constexpr int TILE_GEM        = 9;
static constexpr int TILE_INVISIBLE  = 10;
static constexpr int TILE_TELEPORT   = 11;
static constexpr int TILE_KEY        = 12;
static constexpr int TILE_DOOR       = 13;
static constexpr int TILE_WALL       = 14;
static constexpr int TILE_SPEEDTIME  = 15;
static constexpr int TILE_TRAP       = 16;
static constexpr int TILE_RIVER      = 17;
static constexpr int TILE_POWER      = 18;
static constexpr int TILE_FOREST     = 19;
static constexpr int TILE_TREE       = 20;
static constexpr int TILE_BOMB       = 21;
static constexpr int TILE_LAVA       = 22;
static constexpr int TILE_PIT        = 23;
static constexpr int TILE_TOME       = 24;
static constexpr int TILE_TUNNEL     = 25;
static constexpr int TILE_FREEZE     = 26;
static constexpr int TILE_NUGGET     = 27;
static constexpr int TILE_QUAKE      = 28;
static constexpr int TILE_IBLOCK     = 29;
static constexpr int TILE_IWALL      = 30;
static constexpr int TILE_IDOOR      = 31;
static constexpr int TILE_STOP       = 32;
static constexpr int TILE_TRAP2      = 33;
static constexpr int TILE_ZAP        = 34;
static constexpr int TILE_CREATE     = 35;
static constexpr int TILE_GENERATOR  = 36;
static constexpr int TILE_TRAP3      = 37;
static constexpr int TILE_MBLOCK     = 38;
static constexpr int TILE_TRAP4      = 39;
static constexpr int TILE_PLAYER     = 40;
static constexpr int TILE_SHOWGEMS   = 41;
static constexpr int TILE_TABLET     = 42;
static constexpr int TILE_ZBLOCK     = 43;
static constexpr int TILE_BLOCKSPELL = 44;
static constexpr int TILE_CHANCE     = 45;
static constexpr int TILE_STATUE     = 46;
static constexpr int TILE_WALLVANISH = 47;
// 48-51: KROZ letters K, R, O, Z
static constexpr int TILE_KROZ_K     = 48;
static constexpr int TILE_KROZ_R     = 49;
static constexpr int TILE_KROZ_O     = 50;
static constexpr int TILE_KROZ_Z     = 51;
static constexpr int TILE_OWALL1     = 52;
static constexpr int TILE_OWALL2     = 53;
static constexpr int TILE_OWALL3     = 54;
static constexpr int TILE_CWALL1     = 55;
static constexpr int TILE_CWALL2     = 56;
static constexpr int TILE_CWALL3     = 57;
static constexpr int TILE_OSPELL1    = 58;
static constexpr int TILE_OSPELL2    = 59;
static constexpr int TILE_OSPELL3    = 60;
static constexpr int TILE_CSPELL1    = 61;
static constexpr int TILE_CSPELL2    = 62;
static constexpr int TILE_CSPELL3    = 63;
static constexpr int TILE_GBLOCK     = 64;
static constexpr int TILE_ROCK       = 65;
static constexpr int TILE_EWALL      = 66;
static constexpr int TILE_TRAP5      = 67;
static constexpr int TILE_TBLOCK     = 68;
static constexpr int TILE_TROCK      = 69;
static constexpr int TILE_TGEM       = 70;
static constexpr int TILE_TBLIND     = 71;
static constexpr int TILE_TWHIP      = 72;
static constexpr int TILE_TGOLD      = 73;
static constexpr int TILE_TTREE      = 74;
static constexpr int TILE_ROPE       = 75;
static constexpr int TILE_DROPROPE   = 76;
// 77-80: more DropRope variants
static constexpr int TILE_AMULET     = 81;
static constexpr int TILE_SHOOTRIGHT = 82;
static constexpr int TILE_SHOOTLEFT  = 83;
// 224-231: Trap6-13
static constexpr int TILE_TRAP6      = 224;
static constexpr int TILE_TRAP7      = 225;
static constexpr int TILE_TRAP8      = 226;
static constexpr int TILE_TRAP9      = 227;
static constexpr int TILE_TRAP10     = 228;
static constexpr int TILE_TRAP11     = 229;
static constexpr int TILE_TRAP12     = 230;
static constexpr int TILE_TRAP13     = 231;
// 252: Message
static constexpr int TILE_MESSAGE    = 252;

// ─── Playfield and game dimensions ─────────────────────────────────────────
static constexpr int TOT_OBJECTS = 83;
static constexpr int BOTTOM      = 75;   // max levels (DF array size)
static constexpr int X_BOT       = 2;
static constexpr int X_TOP       = 65;
static constexpr int Y_BOT       = 2;
static constexpr int Y_TOP       = 24;
static constexpr int Y_SIZE      = 23;
static constexpr int X_SIZE      = 64;
static constexpr int T_MAX       = 9;
static constexpr bool G_MOVE     = false;  // gravity move (non-human)
static constexpr bool P_MOVE     = true;   // player move (human)

// ─── Structs ────────────────────────────────────────────────────────────────
// Matches the binary layout of Pascal SaveType record.
// FoundSet is stored as 11 bytes (Pascal 'set of 0..83' = ceil(84/8) = 11 bytes).
#pragma pack(push, 1)
struct SaveType {
    int32_t S_Level;
    int32_t S_Score;
    int32_t S_Gems;
    int32_t S_Whips;
    int32_t S_Teleports;
    int32_t S_Keys;
    int32_t S_WhipPower;
    int32_t S_Difficulty;
    int32_t S_PX;
    int32_t S_PY;
    uint8_t S_FoundSet[11]; // Pascal 'set of 0..83': 84 bits = 11 bytes
    uint8_t S_MixUp;        // Pascal boolean (0/1)
};
#pragma pack(pop)

struct HSType {
    char    Name[16];   // Pascal string[15]: length byte + 15 chars; we store null-terminated
    int32_t HighScore;
    int32_t HighLevel;
};

// ─── FoundSet helpers ───────────────────────────────────────────────────────
// Pascal 'set of 0..83' is an 11-byte (88-bit) bitfield.
// Bits 0..83 are used; bits 84..87 are always zero.
using FoundSet = std::bitset<88>;

inline bool found_has(const FoundSet& fs, int id) { return fs.test(id); }
inline void found_add(FoundSet& fs, int id)        { fs.set(id); }
inline void found_remove(FoundSet& fs, int id)     { fs.reset(id); }

// Serialize/deserialize FoundSet to the 11-byte on-disk format
inline void found_to_bytes(const FoundSet& fs, uint8_t out[11]) {
    for (int i = 0; i < 11; i++) {
        uint8_t b = 0;
        for (int bit = 0; bit < 8 && (i*8+bit) < 88; bit++)
            if (fs.test(i*8+bit)) b |= (1 << bit);
        out[i] = b;
    }
}
inline void found_from_bytes(FoundSet& fs, const uint8_t in[11]) {
    fs.reset();
    for (int i = 0; i < 11; i++)
        for (int bit = 0; bit < 8 && (i*8+bit) < 88; bit++)
            if (in[i] & (1 << bit)) fs.set(i*8+bit);
}
