#!/usr/bin/env python3
"""
Extract level data from KINGDOM2.INC (FP strings) and KINGDOM1.INC (DF strings)
and output src/levels_data.hpp containing:
  - LEVEL_FP[25][23][64]   — per-level floor-plan byte arrays (CP437 raw bytes)
  - DF_STRINGS[76][223]    — object-count strings for procedural levels
  - LevelFlags struct array — per-level boolean flags

The FP strings must be read as raw CP437 bytes (file is DOS-encoded).
"""

import re
import os
import sys

SCRIPT_DIR  = os.path.dirname(os.path.abspath(__file__))
KINGDOM_DIR = os.path.join(SCRIPT_DIR, "..", "..")  # KINGDOM/ directory
SRC_DIR     = os.path.join(SCRIPT_DIR, "..", "src")
OUT_PATH    = os.path.join(SRC_DIR, "levels_data.hpp")

KINGDOM2_PATH = os.path.join(KINGDOM_DIR, "KINGDOM2.INC")
KINGDOM1_PATH = os.path.join(KINGDOM_DIR, "KINGDOM1.INC")

X_SIZE = 64
Y_SIZE = 23

# ─── Convert_Format character → tile ID lookup table ─────────────────────────
# Entries explicitly set here override the "raw byte value" else-clause default.
# Byte values not in this dict use identity mapping (byte_value → tile_id = byte_value).
CHAR_TO_TILE = {
    0x20: 0,   # space → null/empty
    ord('1'): 1, ord('2'): 2, ord('3'): 3,
    ord('X'): 4,  ord('W'): 5,  ord('L'): 6,  ord('C'): 7,
    ord('S'): 8,  ord('+'): 9,  ord('I'): 10, ord('T'): 11,
    ord('K'): 12, ord('D'): 13, ord('#'): 14, ord('F'): 15,
    ord('.'): 16, ord('R'): 17, ord('Q'): 18, ord('/'): 19,
    ord('\\'): 20, ord('B'): 21, ord('V'): 22, ord('='): 23,
    ord('A'): 24, ord('U'): 25, ord('Z'): 26, ord('*'): 27,
    ord('E'): 28, ord(';'): 29, ord(':'): 30, ord('`'): 31,
    ord('-'): 32, ord('@'): 33, ord('%'): 34, ord(']'): 35,
    ord('G'): 36, ord('('): 37, ord('M'): 38, ord(')'): 39,
    ord('P'): 40, ord('&'): 41, ord('!'): 42, ord('O'): 43,
    ord('H'): 44, ord('?'): 45, ord('>'): 46, ord('N'): 47,
    ord('<'): 48, ord('['): 49, ord('|'): 50, ord('"'): 51,
    ord('4'): 52, ord('5'): 53, ord('6'): 54, ord('7'): 55,
    ord('8'): 56, ord('9'): 57,
    0xF1: 58, 0xF2: 59, 0xF3: 60,  # OSpell1-3  (ALT-241..243)
    0xF4: 61, 0xF5: 62, 0xF6: 63,  # CSpell1-3  (ALT-244..246)
    ord('Y'): 64, ord('0'): 65, ord('~'): 66, ord('$'): 67,
    0x91: 68, 0x92: 69, 0x93: 70, 0x94: 71,  # TBlock/TRock/TGem/TBlind
    0x95: 72, 0x96: 73, 0x97: 74,             # TWhip/TGold/TTree
    0xB3: 75,                                  # Rope     (ALT-179)
    0xB9: 76, 0xBA: 77, 0xBB: 78, 0xBC: 79, 0xBD: 80,  # DropRope (ALT-185..189)
    0x83: 81,  # Amulet     (ALT-131)
    0xAF: 82,  # ShootRight (ALT-175)
    0xAE: 83,  # ShootLeft  (ALT-174)
    # Bytes 0xE0-0xE7 (224-231) and 0xFC (252) are identity-mapped by the else clause.
    # Bytes 0xC3 (195) and other punct/letter bytes are also identity-mapped.
}

def build_tile_table():
    """Build a 256-entry table: cp437_byte → tile_id."""
    table = list(range(256))  # default: identity (else clause)
    for byte, tile in CHAR_TO_TILE.items():
        table[byte] = tile
    return table

# ─── Parse KINGDOM2.INC — extract FP string arrays per level ─────────────────
def extract_level_fp(path):
    """Returns dict: level_num → list of 23 byte arrays (each 64 bytes)."""
    with open(path, 'rb') as f:
        data = f.read()
    # Normalize line endings
    lines = data.replace(b'\r\n', b'\n').split(b'\n')

    levels = {}
    current_level = None
    current_fp = {}

    for line in lines:
        # Detect procedure start
        m = re.match(rb'procedure Level(\d+);', line.strip())
        if m:
            current_level = int(m.group(1))
            current_fp = {}
            continue

        if current_level is None:
            continue

        # Detect FP assignment: FP[n]:= '...'
        m = re.match(rb"\s*FP\[(\d+)\]:=\s*'(.*?)';", line)
        if m:
            idx  = int(m.group(1))
            content = m.group(2)  # raw CP437 bytes
            # Pad/truncate to exactly X_SIZE bytes
            if len(content) < X_SIZE:
                content = content + b' ' * (X_SIZE - len(content))
            else:
                content = content[:X_SIZE]
            current_fp[idx] = content
            continue

        # Detect end of procedure
        if b'Convert_Format' in line and current_level is not None:
            # Collect all 23 rows, defaulting to spaces
            rows = []
            for row in range(1, Y_SIZE + 1):
                rows.append(current_fp.get(row, b' ' * X_SIZE))
            levels[current_level] = rows
            current_level = None
            current_fp = {}

    return levels

# ─── Parse KINGDOM1.INC — extract LevelFlags and DF strings ──────────────────
# The DF strings are pure ASCII, defined in Define_Levels procedure.
def extract_df_strings(path):
    """Returns dict: level_num → string (up to 222 chars).
    Handles multi-line Pascal string concatenation:
        DF[3]:=
        '...' +
        '...' +
        '...';
    """
    with open(path, 'rb') as f:
        data = f.read()
    lines = data.replace(b'\r\n', b'\n').split(b'\n')

    dfs = {}
    in_define = False
    current_idx = None
    current_buf = b''

    for line in lines:
        if b'procedure Define_Levels' in line:
            in_define = True
            continue
        if not in_define:
            continue
        if b'end;' in line and b'{ Define_Levels }' in line:
            break

        # Start of a new DF assignment
        m = re.match(rb"\s*DF\[(\d+)\]:=", line)
        if m:
            current_idx = int(m.group(1))
            current_buf = b''
            # Fall through to collect quoted strings on this same line

        if current_idx is not None:
            # Collect all quoted substrings on this line
            for q in re.findall(rb"'([^']*)'", line):
                current_buf += q
            # Check if this line terminates the assignment (ends with ';)
            stripped = line.rstrip()
            if stripped.endswith(b"';") or stripped.endswith(b"' ;"):
                dfs[current_idx] = current_buf[:222].decode('latin-1')
                current_idx = None
                current_buf = b''

    return dfs

# ─── Per-level special flags (hand-coded from KINGDOM2.INC procedure bodies) ──
# Format: level_num → dict of flag name → value
LEVEL_FLAGS = {
    6:  {'HideOpenWall': True},
    8:  {'LavaFlow': True, 'LavaRate': 75, 'GravOn': True, 'GravRate': 0, 'Sideways': True},
    10: {'HideGems': True},
    12: {'LavaFlow': True, 'LavaRate': 30},
    14: {},
    16: {'HideStairs': True, 'HideOpenWall': True},
    18: {'TreeRate': 35},
    22: {'HideCreate': True},
    24: {'LavaFlow': True, 'LavaRate': 75, 'GravOn': True, 'GravRate': 0, 'Sideways': True},
    25: {'MagicEWalls': True},
}

# ─── Generate C++ header ──────────────────────────────────────────────────────
def write_header(levels, dfs, tile_table, out_path):
    lines = [
        "// Auto-generated by generate_levels.py — DO NOT EDIT",
        "// Level floor-plan data, object-count strings, and tile conversion table.",
        "#pragma once",
        "#include <cstdint>",
        "",
    ]

    # ── Tile conversion table (256 entries) ──────────────────────────────────
    lines.append("// convert_format_table[cp437_byte] → tile_id")
    lines.append("static const uint8_t CONVERT_FORMAT_TABLE[256] = {")
    for i in range(0, 256, 16):
        row = ", ".join(f"{tile_table[i+j]:3d}" for j in range(16))
        lines.append(f"    {row},  // 0x{i:02X}")
    lines.append("};")
    lines.append("")

    # ── FP data per level ─────────────────────────────────────────────────────
    # LEVEL_FP_DATA[level_idx][row_idx][col_idx]
    # level_idx 0..24 corresponds to levels 1..25
    lines.append("// FP layout data: LEVEL_FP_DATA[level_1based-1][row 0..22][col 0..63]")
    lines.append("static const uint8_t LEVEL_FP_DATA[25][23][64] = {")
    for lvl in range(1, 26):
        rows = levels.get(lvl, None)
        if rows is None:
            lines.append(f"    {{  // Level {lvl}: procedural (no FP data)")
            for r in range(Y_SIZE):
                lines.append("        {" + ", ".join(["0x20"] * X_SIZE) + "},")
            lines.append("    },")
        else:
            lines.append(f"    {{  // Level {lvl}")
            for r, row in enumerate(rows):
                hex_bytes = ", ".join(f"0x{b:02X}" for b in row)
                lines.append(f"        {{{hex_bytes}}},  // row {r+1}")
            lines.append("    },")
    lines.append("};")
    lines.append("")

    # ── DF strings ────────────────────────────────────────────────────────────
    lines.append("// Object-count strings: DF_STRINGS[level_1based][0..221]")
    lines.append("// Odd levels (3,5,7,...) use procedural generation with these counts.")
    lines.append("static const char DF_STRINGS[76][223] = {")
    for i in range(76):
        s = dfs.get(i, "")
        # Escape backslashes and quotes
        escaped = s.replace('\\', '\\\\').replace('"', '\\"')
        # Pad to 222 chars
        while len(escaped) < 222:
            escaped += ' '
        lines.append(f'    "{escaped[:222]}",  // DF[{i}]')
    lines.append("};")
    lines.append("")

    # ── Level flags ───────────────────────────────────────────────────────────
    lines.append("struct LevelFlagsData {")
    lines.append("    bool LavaFlow, GravOn, Sideways, HideGems, HideStairs;")
    lines.append("    bool HideOpenWall, HideCreate, HideRock, HideMBlock, MagicEWalls;")
    lines.append("    int  LavaRate, GravRate, TreeRate;")
    lines.append("};")
    lines.append("static const LevelFlagsData LEVEL_FLAGS[26] = {  // [0] unused")
    lines.append("    {},  // [0]")
    for lvl in range(1, 26):
        flags = LEVEL_FLAGS.get(lvl, {})
        lava     = "true" if flags.get("LavaFlow")     else "false"
        grav     = "true" if flags.get("GravOn")       else "false"
        side     = "true" if flags.get("Sideways")     else "false"
        hgems    = "true" if flags.get("HideGems")     else "false"
        hstair   = "true" if flags.get("HideStairs")   else "false"
        howall   = "true" if flags.get("HideOpenWall") else "false"
        hcreate  = "true" if flags.get("HideCreate")   else "false"
        hrock    = "true" if flags.get("HideRock")     else "false"
        hmblock  = "true" if flags.get("HideMBlock")   else "false"
        magicew  = "true" if flags.get("MagicEWalls")  else "false"
        lrate    = flags.get("LavaRate", 0)
        grate    = flags.get("GravRate", 20)
        trate    = flags.get("TreeRate", -1)
        lines.append(
            f"    {{{lava},{grav},{side},{hgems},{hstair},{howall},{hcreate},{hrock},{hmblock},{magicew},{lrate},{grate},{trate}}},  // [{lvl}]"
        )
    lines.append("};")
    lines.append("")

    with open(out_path, "w") as f:
        f.write("\n".join(lines))
    print(f"Written: {out_path}")

if __name__ == "__main__":
    print("Extracting level data from Pascal sources...")
    levels  = extract_level_fp(KINGDOM2_PATH)
    dfs     = extract_df_strings(KINGDOM1_PATH)
    table   = build_tile_table()
    print(f"  Loaded {len(levels)} hand-authored levels: {sorted(levels.keys())}")
    print(f"  Loaded {len(dfs)} DF strings")
    write_header(levels, dfs, table, OUT_PATH)
    print("Done.")
