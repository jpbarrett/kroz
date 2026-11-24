#!/usr/bin/env python3
"""
Extract level data from every Kroz variant in ../../../../ (the source/ tree)
and write one C++ header per game:  src/levels_data_<game>.hpp

Each header holds, inside its own namespace (so all of them can be included
together):
  CONVERT_FORMAT_TABLE[256]      - that game's own Convert_Format char -> tile map
  LEVEL_FP_DATA[N][23][64]       - floor plans for hand-authored levels
  HAS_FP[N+1]                    - true if level n is hand-authored
  DF_STRINGS[N+1][223]           - object-count strings for random levels
  LEVEL_FLAGS[N+1]               - per-level flags / rates / glyphs / timers
  LEVEL_SET                      - a LevelSet descriptor (see src/level_set.hpp)

Everything is parsed from the original Pascal source (raw CP437 bytes):
  - FP[] rows from each `procedure LevelN`
  - DF[] strings from `procedure Define_Levels`
  - tile table from the game's `procedure Convert_Format` case statement
  - flags from statements in each LevelN body, simulated in order, so that
    anything Convert_Format resets is handled correctly
  - Super Kroz "special conditions" (`if Level=N then ...`) that the main
    program applies after the level dispatch
  - the level -> procedure mapping from `procedure Next_Level` / the main
    program's `case Level of` dispatch

Usage:  python3 generate_variant_levels.py [game ...]      (default: all)
"""

import os
import re
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
SRC_DIR    = os.path.normpath(os.path.join(SCRIPT_DIR, "..", "src"))
ROOT       = os.path.normpath(os.path.join(SCRIPT_DIR, "..", "..", "..", ".."))  # source/

X_SIZE, Y_SIZE, DF_LEN = 64, 23, 222
T_KEEP = -32768          # timer not overridden by this level
NUM_TIMERS = 10          # T[0..9]

# ─── Game catalogue ──────────────────────────────────────────────────────────
# level_files : files containing `procedure LevelN` bodies (+ Convert_Format /
#               Define_Levels, which are searched for across all listed files)
# dispatch    : file containing the `case Level of ... Create_PlayField` dispatch
GAMES = {
    "kingdom": dict(
        title="Kingdom of Kroz II", dir="KROZTRLI/KINGDOM",
        files=["KINGDOM1.INC", "KINGDOM2.INC", "KINGDOM5.INC"]),
    "caverns": dict(
        title="Caverns of Kroz II", dir="KROZTRLI/CAVERNS",
        files=["CAVERNS1.INC", "CAVERNS2.INC", "CAVERNS5.INC"]),
    "dungeons": dict(
        title="Dungeons of Kroz II", dir="KROZTRLI/DUNGEON",
        files=["DUNGEON1.INC", "DUNGEON2.INC", "DUNGEON5.INC"]),
    "return": dict(
        title="Return to Kroz", dir="SUPERKZ/RETURN",
        files=["RETURN.LEV", "RETURN.PAS"]),
    "temple": dict(
        title="Temple of Kroz", dir="SUPERKZ/TEMPLE",
        files=["TEMPLE.LEV", "TEMPLE.PAS"]),
    "crusade": dict(
        title="The Final Crusade of Kroz", dir="SUPERKZ/FINAL",
        files=["CRUSADE.LEV", "CRUSADE.PAS"]),
    "lost": dict(
        title="The Lost Adventures of Kroz", dir="LOSTKROZ/MASTER",
        files=["LOST1.LEV", "LOST2.LEV", "LOST2B.LEV", "LOST5.MOV"]),
    "lost_demo": dict(
        title="The Lost Adventures of Kroz (ADVKROZ demo/reviewer build)",
        dir="ADVKROZ/DEMO",
        files=["LOST1D.LEV", "LOST2D.LEV", "LOST2BD.LEV", "LOST5D.MOV"]),
}

LICENSE = """\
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
"""

# ─── Pascal helpers ──────────────────────────────────────────────────────────
def strip_comments(src: str) -> str:
    """Remove { } and (* *) comments, leaving string literals intact.
    Text is latin-1 decoded so each char is exactly one CP437 byte."""
    out, i, n = [], 0, len(src)
    while i < n:
        c = src[i]
        if c == "'":                                   # string literal
            j = i + 1
            while j < n:
                if src[j] == "'":
                    if j + 1 < n and src[j + 1] == "'":
                        j += 2; continue
                    break
                j += 1
            out.append(src[i:j + 1]); i = j + 1
        elif c == "{":
            j = src.find("}", i + 1); i = n if j < 0 else j + 1
            out.append(" ")
        elif src.startswith("(*", i):
            j = src.find("*)", i + 2); i = n if j < 0 else j + 2
            out.append(" ")
        else:
            out.append(c); i += 1
    return "".join(out)

STR_RE = r"'((?:[^']|'')*)'"

def pas_str(s: str) -> str:
    return s.replace("''", "'")

def split_statements(body: str):
    """Split a Pascal statement list on ';' (outside strings), flattening
    begin/end blocks. Good enough for the simple level bodies."""
    stmts, cur, i = [], [], 0
    while i < len(body):
        c = body[i]
        if c == "'":
            m = re.match(STR_RE, body[i:])
            cur.append(m.group(0)); i += len(m.group(0)); continue
        if c == ";":
            stmts.append("".join(cur)); cur = []
        else:
            cur.append(c)
        i += 1
    stmts.append("".join(cur))
    res = []
    for s in stmts:
        s = re.sub(r"\b(begin|end)\b", " ", s, flags=re.I).strip()
        if s:
            res.append(s)
    return res

def read_text(path: str) -> str:
    """Read a Pascal source as latin-1 (1 char == 1 CP437 byte), comments removed."""
    with open(path, "rb") as f:
        raw = f.read().decode("latin-1").replace("\r\n", "\n").replace("\r", "\n")
    return strip_comments(raw)

def find_proc(text: str, name: str, last=True):
    """Return the body (between begin..matching end) of `procedure name;`.
    Picks the implementation (last occurrence) by default."""
    hits = [m for m in re.finditer(r"(?im)^\s*procedure\s+%s\s*;" % re.escape(name), text)]
    for m in (reversed(hits) if last else hits):
        start = m.end()
        b = re.search(r"(?i)\bbegin\b", text[start:])
        if not b:
            continue
        # make sure no other `procedure` header intervenes (forward decl in interface)
        if re.search(r"(?im)^\s*procedure\s", text[start:start + b.start()]):
            continue
        pos, depth = start + b.end(), 1
        tok = re.compile(r"(?i)'(?:[^']|'')*'|\b(begin|case|end)\b")
        while depth:
            t = tok.search(text, pos)
            if not t:
                raise ValueError("unterminated procedure " + name)
            pos = t.end()
            w = (t.group(1) or "").lower()
            if w in ("begin", "case"):
                depth += 1
            elif w == "end":
                depth -= 1
        return text[start + b.end():t.start()]
    return None

# ─── Extraction ──────────────────────────────────────────────────────────────
ASSIGN_RE = re.compile(r"(?i)^\s*([A-Za-z_]\w*)(?:\[(\d+)\])?\s*:=\s*(.+?)\s*$")

def parse_value(v: str):
    v = v.strip()
    if v.lower() in ("true", "false"):
        return v.lower() == "true"
    if v.startswith("#"):
        return int(v[1:])
    m = re.fullmatch(STR_RE, v)
    if m and len(pas_str(m.group(1))) == 1:
        return ord(pas_str(m.group(1)))
    return int(v)

FLAG_NAMES = {  # pascal name (lower) -> flags dict key
    "lavaflow": "LavaFlow", "gravon": "GravOn", "sideways": "Sideways",
    "hidegems": "HideGems", "hidestairs": "HideStairs", "hideopenwall": "HideOpenWall",
    "hidecreate": "HideCreate", "hiderock": "HideRock", "hidemblock": "HideMBlock",
    "magicewalls": "MagicEWalls", "hidetrap": "HideTrap", "hidelevel": "HideLevel",
    "lavarate": "LavaRate", "gravrate": "GravRate", "treerate": "TreeRate",
    "evaporate": "EvapoRate",
    "slow": "SlowCh", "medium": "MediumCh", "fast": "FastCh",
}

def new_flags():
    return dict(LavaFlow=False, GravOn=False, Sideways=False, HideGems=False,
                HideStairs=False, HideOpenWall=False, HideCreate=False,
                HideRock=False, HideMBlock=False, MagicEWalls=False,
                HideTrap=False, HideLevel=False,
                LavaRate=0, GravRate=20, TreeRate=-1, EvapoRate=-1,
                SlowCh=0, MediumCh=0, FastCh=0,
                FloorPattern=False, FloorTile=0, CF1=0, CF2=0, BF1=0, BF2=0,
                FoundAdd=-1, Special=False,
                T=[T_KEEP] * NUM_TIMERS)

def apply_statement(flags, stmt, where, warnings):
    m = re.fullmatch(r"(?i)MakeFloor\s*\(\s*#(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\)", stmt)
    if m:
        a = [int(x) for x in m.groups()]
        flags.update(FloorPattern=True, FloorTile=a[0], CF1=a[1], CF2=a[2], BF1=a[3], BF2=a[4])
        return
    m = re.fullmatch(r"(?i)FoundSet\s*:=\s*FoundSet\s*\+\s*\[\s*(\d+)\s*\]", stmt)
    if m:
        flags["FoundAdd"] = int(m.group(1))
        return
    m = ASSIGN_RE.match(stmt)
    if not m:
        warnings.append(f"{where}: unhandled statement: {stmt!r}")
        return
    name, idx, val = m.group(1).lower(), m.group(2), m.group(3)
    if name == "t" and idx is not None:
        flags["T"][int(idx)] = parse_value(val)
    elif name in FLAG_NAMES:
        flags[FLAG_NAMES[name]] = parse_value(val)
    else:
        warnings.append(f"{where}: unknown assignment: {stmt!r}")

def convert_format_info(text):
    """Return (tile_table[256], set of flag-keys that Convert_Format resets)."""
    body = strip_comments(find_proc(text, "Convert_Format"))
    table = list(range(256))                    # `else` clause: raw byte value
    cpos = re.search(r"(?i)\bcase\b.*?\bof\b", body, re.S)
    pre, cases = body[:cpos.start()], body[cpos.end():]
    # each label is  'c':  or  'c','d':  at the start of a line
    labels = list(re.finditer(r"(?m)^\s*((?:'(?:[^']|'')'\s*,?\s*)+):", cases))
    for k, m in enumerate(labels):
        branch_end = labels[k + 1].start() if k + 1 < len(labels) else len(cases)
        branch = cases[m.end():branch_end]
        branch = re.split(r"(?im)^\s*else\b", branch)[0]
        chars = [pas_str(c) for c in re.findall(STR_RE, m.group(1))]
        if re.match(r"\s*PF\s*\[[^\]]*\]\s*:=\s*Null\b", branch, re.I):
            tile = 0
        else:
            t = re.search(r"PF\s*\[[^\]]*\]\s*:=\s*(\d+)", branch)
            if not t:
                raise ValueError("cannot find tile for case label " + m.group(1))
            tile = int(t.group(1))
        for c in chars:
            table[ord(c)] = tile
    resets = set()
    for s in split_statements(pre):
        m = ASSIGN_RE.match(s)
        if m and m.group(1).lower() in FLAG_NAMES and m.group(2) is None:
            resets.add(FLAG_NAMES[m.group(1).lower()])
    return table, resets

def extract_define_levels(text):
    body = strip_comments(find_proc(text, "Define_Levels"))
    dfs = {}
    for stmt in split_statements(body):
        m = re.match(r"(?is)^DF\s*\[\s*(\d+)\s*\]\s*:=\s*(.*)$", stmt)
        if not m:
            continue
        parts = re.findall(STR_RE, m.group(2))
        dfs[int(m.group(1))] = "".join(pas_str(p) for p in parts)
    return dfs

def extract_dispatch(text):
    """Return {level_number: procedure_name} from the `case Level of` dispatch."""
    clean = strip_comments(text)
    for m in re.finditer(r"(?is)\bcase\s+Level\s+of(.*?)\belse\s+Create_PlayField", clean):
        pairs = re.findall(r"(?i)\b(\d+)\s*:\s*(Level\d+)\b", m.group(1))
        if pairs:
            return {int(n): p for n, p in pairs}
    raise ValueError("no Level dispatch found")

def is_flag_statement(stmt):
    if re.fullmatch(r"(?i)FoundSet\s*:=\s*FoundSet\s*\+\s*\[\s*\d+\s*\]", stmt):
        return True
    m = ASSIGN_RE.match(stmt)
    return bool(m) and (m.group(1).lower() in FLAG_NAMES or
                        (m.group(1).lower() == "t" and m.group(2) is not None))

def extract_special_conditions(text):
    """Per-level "special conditions" the main program applies after loading a
    level, e.g. Kingdom `if Level=9 then TreeRate:=40;` or the Super Kroz block
    after the dispatch.  Only single-line `if Level=N then ...` whose statements
    are all flag assignments are taken; End_Routine and multi-line game logic
    are left to the engine.  Returns {level: [statement lists]} (deduplicated,
    since some games repeat the block at their restore-game site)."""
    res = {}
    for lm in re.finditer(r"(?im)^[ \t]*if\s+Level\s*=\s*(\d+)\s+then\s+(begin\s+(.*?)\bend\b|[^;\n]*)\s*;?[ \t]*$",
                          text):
        body = lm.group(3) if lm.group(3) is not None else lm.group(2)
        stmts = split_statements(body)
        if not stmts or not all(is_flag_statement(x) for x in stmts):
            continue
        lst = res.setdefault(int(lm.group(1)), [])
        if stmts not in lst:
            lst.append(stmts)
    return res

def extract_level_proc(text, name):
    body = find_proc(text, name)
    if body is None:
        return None
    clean = strip_comments(body)
    rows, stmts = {}, []
    for s in split_statements(clean):
        m = re.fullmatch(r"(?is)FP\s*\[\s*(\d+)\s*\]\s*:=\s*" + STR_RE, s)
        if m:
            rows[int(m.group(1))] = pas_str(m.group(2))
        else:
            stmts.append(s)
    return rows, stmts

def extract_game(key):
    g = GAMES[key]
    base = os.path.join(ROOT, g["dir"])
    texts = {f: read_text(os.path.join(base, f)) for f in g["files"]}
    whole = "\n".join(texts.values())
    warnings = []

    def first_with(pattern):
        for f, t in texts.items():
            if re.search(pattern, t, re.I | re.M):
                yield f, t

    # Number of levels: the level that triggers End_Routine (Kingdom declares
    # Bottom=75 but ends at 25); otherwise the `Bottom` constant.
    bottom = int(re.search(r"(?i)\bBottom\s*=\s*(\d+)", whole).group(1))
    end = re.search(r"(?i)\bif\s+Level\s*=\s*(\d+)\s+then\s+End_Routine", whole)
    if end:
        bottom = min(bottom, int(end.group(1)))

    # Convert_Format / Define_Levels implementations
    cf_text = next(t for f, t in first_with(r"^\s*procedure\s+Convert_Format\s*;\s*\n\s*var"))
    table, cf_resets = convert_format_info(cf_text)
    dl_text = next(t for f, t in first_with(r"^\s*procedure\s+Define_Levels\s*;\s*\n\s*begin"))
    dfs = extract_define_levels(dl_text)

    dispatch = None
    for f, t in texts.items():
        try:
            dispatch = extract_dispatch(t); break
        except ValueError:
            pass
    specials = {}
    for f, t in texts.items():
        for lvl, lists in extract_special_conditions(t).items():
            for lst in lists:
                if lst not in specials.setdefault(lvl, []):
                    specials[lvl].append(lst)

    # MixUp mode (secret difficulty): `if MixUp then Level:=random(N)+2`
    mx = re.search(r"(?i)\bif\s+MixUp\s+then\s+Level\s*:=\s*random\s*\(\s*(\d+)\s*\)\s*\+\s*2", whole)
    mixup_range = int(mx.group(1)) if mx else 0

    fp, flags = {}, {}
    for lvl in range(1, bottom + 1):
        fl = new_flags()
        proc = dispatch.get(lvl)
        if proc:
            if proc != f"Level{lvl}":
                warnings.append(f"level {lvl} dispatches to {proc}")
            got = None
            for t in texts.values():
                got = extract_level_proc(t, proc)
                if got:
                    break
            if not got:
                raise ValueError(f"{key}: {proc} not found")
            rows, stmts = got
            grid = []
            for r in range(1, Y_SIZE + 1):
                if r not in rows:
                    raise ValueError(f"{key}: {proc} does not set FP[{r}]")
                row = rows[r]
                if len(row) > X_SIZE:
                    # FP is string[64]: Pascal silently truncates the assignment.
                    warnings.append(f"level {lvl} row {r}: {len(row)} chars, truncated to {X_SIZE} as Pascal does")
                    row = row[:X_SIZE]
                elif len(row) < X_SIZE:
                    # Convert_Format does `tempstr := copy(FP[y], x, 1)`; past the
                    # end copy() returns '' and tempstr[1] keeps the previous
                    # column's byte, so the last char repeats to column 64.
                    warnings.append(f"level {lvl} row {r}: {len(row)} chars, padded by repeating last char as Pascal does")
                    row = row + row[-1] * (X_SIZE - len(row))
                grid.append(row.encode("latin-1"))
            fp[lvl] = grid
            # Simulate statement order: Convert_Format resets some flags.
            for s in stmts:
                if re.fullmatch(r"(?i)Convert_Format", s):
                    base_flags = new_flags()
                    for k in cf_resets:
                        fl[k] = base_flags[k]
                    continue
                apply_statement(fl, s, f"{proc}", warnings)
        for lst in specials.get(lvl, []):
            for s in lst:
                apply_statement(fl, s, f"special condition level {lvl}", warnings)
        fl["Special"] = lvl in specials
        flags[lvl] = fl

    for n, s in dfs.items():
        if len(s) > DF_LEN:
            warnings.append(f"DF[{n}] is {len(s)} chars, truncated to {DF_LEN} (Field = string[222])")
        if n > bottom:
            warnings.append(f"DF[{n}] beyond Bottom={bottom}")
    if dispatch and max(dispatch) > bottom:
        raise ValueError(f"{key}: dispatch to level {max(dispatch)} beyond {bottom}")
    return dict(key=key, title=g["title"], dir=g["dir"], files=g["files"],
                bottom=bottom, mixup_range=mixup_range, table=table, fp=fp, dfs=dfs, flags=flags,
                warnings=warnings)

# ─── Header output ───────────────────────────────────────────────────────────
def b(v): return "true" if v else "false"

def c_string(s: str) -> str:
    out = []
    for ch in s:
        o = ord(ch)
        if ch in '\\"':
            out.append("\\" + ch)
        elif 32 <= o < 127:
            out.append(ch)
        else:
            out.append("\\x%02X\"\"" % o)
    return "".join(out)

def write_header(g):
    n, key = g["bottom"], g["key"]
    ns = f"levels_{key}"
    L = [LICENSE, "",
         f"// Auto-generated by generate_variant_levels.py — DO NOT EDIT",
         f"// Level data for: {g['title']}",
         f"// Extracted from: source/{g['dir']}/ ({', '.join(g['files'])})",
         "#pragma once",
         '#include "level_set.hpp"',
         "",
         f"namespace {ns} {{",
         "",
         f"constexpr int NUM_LEVELS = {n};",
         "",
         "// convert_format_table[cp437_byte] → tile_id (from this game's Convert_Format)",
         "static const uint8_t CONVERT_FORMAT_TABLE[256] = {"]
    t = g["table"]
    for i in range(0, 256, 16):
        L.append("    " + ", ".join(f"{t[i+j]:3d}" for j in range(16)) + f",  // 0x{i:02X}")
    L += ["};", ""]

    hand = sorted(g["fp"])
    L.append(f"// Hand-authored levels: {', '.join(map(str, hand))}")
    L.append("// All other levels are procedural (create_playfield() with DF_STRINGS).")
    L.append("static const bool HAS_FP[NUM_LEVELS + 1] = {  // [0] unused")
    L.append("    false,")
    for lvl in range(1, n + 1):
        L.append(f"    {b(lvl in g['fp'])},  // [{lvl}]")
    L += ["};", ""]

    L.append("// FP layout data: LEVEL_FP_DATA[level_1based-1][row 0..22][col 0..63]")
    L.append("// Procedural levels are zero-filled (never loaded; see HAS_FP).")
    L.append("static const uint8_t LEVEL_FP_DATA[NUM_LEVELS][LS_Y_SIZE][LS_X_SIZE] = {")
    for lvl in range(1, n + 1):
        rows = g["fp"].get(lvl)
        if rows is None:
            L.append(f"    {{}},  // Level {lvl}: procedural")
            continue
        L.append(f"    {{  // Level {lvl}")
        for r, row in enumerate(rows):
            L.append("        {" + ", ".join(f"0x{x:02X}" for x in row) + f"}},  // row {r+1}")
        L.append("    },")
    L += ["};", ""]

    L.append("// Object-count strings: DF_STRINGS[level_1based][0..221]  (3 chars per object)")
    L.append("static const char DF_STRINGS[NUM_LEVELS + 1][LS_DF_LEN + 1] = {")
    for i in range(n + 1):
        s = (g["dfs"].get(i, "") + " " * DF_LEN)[:DF_LEN]
        L.append(f'    "{c_string(s)}",  // DF[{i}]')
    L += ["};", ""]

    L.append("// Per-level flags. Glyph 0 = keep previous; T_KEEP = timer not overridden;")
    L.append("// EvapoRate -1 = keep previous; FoundAdd -1 = none.  Field order: see VariantLevelFlags.")
    L.append("static const VariantLevelFlags LEVEL_FLAGS[NUM_LEVELS + 1] = {")
    L.append("    {},  // [0]")
    for lvl in range(1, n + 1):
        f = g["flags"][lvl]
        tim = ", ".join("T_KEEP" if v == T_KEEP else str(v) for v in f["T"])
        L.append(
            "    {"
            f"{b(f['LavaFlow'])},{b(f['GravOn'])},{b(f['Sideways'])},{b(f['HideGems'])},"
            f"{b(f['HideStairs'])},{b(f['HideOpenWall'])},{b(f['HideCreate'])},{b(f['HideRock'])},"
            f"{b(f['HideMBlock'])},{b(f['MagicEWalls'])},{b(f['HideTrap'])},{b(f['HideLevel'])}, "
            f"{f['LavaRate']},{f['GravRate']},{f['TreeRate']},{f['EvapoRate']}, "
            f"{f['SlowCh']},{f['MediumCh']},{f['FastCh']}, "
            f"{b(f['FloorPattern'])},{f['FloorTile']},{f['CF1']},{f['CF2']},{f['BF1']},{f['BF2']}, "
            f"{f['FoundAdd']},{b(f['Special'])}, "
            f"{{{tim}}}}},  // [{lvl}]")
    L += ["};", ""]

    L += [f"static const LevelSet LEVEL_SET = {{",
          f'    "{key}",',
          f'    "{c_string(g["title"])}",',
          f"    NUM_LEVELS,",
          f"    {g['mixup_range']},  // MixUp: Level = random({g['mixup_range']}) + 2",
          f"    CONVERT_FORMAT_TABLE,",
          f"    LEVEL_FP_DATA,",
          f"    HAS_FP,",
          f"    DF_STRINGS,",
          f"    LEVEL_FLAGS,",
          "};", "",
          f"}}  // namespace {ns}", ""]

    path = os.path.join(SRC_DIR, f"levels_data_{key}.hpp")
    with open(path, "w", encoding="utf-8") as fh:
        fh.write("\n".join(L))
    return path

def main(argv):
    keys = argv or list(GAMES)
    for key in keys:
        g = extract_game(key)
        path = write_header(g)
        hand = sorted(g["fp"])
        print(f"{key:10s} {len(hand):2d} hand-authored / {g['bottom']} levels, "
              f"{len(g['dfs'])} DF strings -> {os.path.relpath(path, SRC_DIR + '/..')}")
        for w in g["warnings"]:
            print(f"    warning: {w}")

if __name__ == "__main__":
    main(sys.argv[1:])
