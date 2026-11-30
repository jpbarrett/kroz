#!/usr/bin/env python3
"""
Generate CP437 font atlas as a C++ header (src/font_data.hpp).
Output: 256 glyphs x 16 bytes each = FONT_8X16[256][16]
Each byte is a row of 8 pixels; bit 7 = leftmost pixel.

Font source priority:
  1. OTB bitmap font (e.g. VileR's Ultimate Oldschool PC Font Pack) via fonttools
  2. Raw 4096-byte VGA binary (assets/vga8x16.fnt), CP437-indexed
  3. PSF1 Linux console fonts (fallback, glyphs may differ from IBM VGA)
"""

import gzip
import os
import sys

# CP437 byte value -> Unicode code point mapping (complete table)
CP437_TO_UNICODE = [
    # 0x00-0x1F
    0x0020, 0x263A, 0x263B, 0x2665, 0x2666, 0x2663, 0x2660, 0x2022,
    0x25D8, 0x25CB, 0x25D9, 0x2642, 0x2640, 0x266A, 0x266B, 0x263C,
    0x25BA, 0x25C4, 0x2195, 0x203C, 0x00B6, 0x00A7, 0x25AC, 0x21A8,
    0x2191, 0x2193, 0x2192, 0x2190, 0x221F, 0x2194, 0x25B2, 0x25BC,
    # 0x20-0x7F (ASCII)
    0x0020, 0x0021, 0x0022, 0x0023, 0x0024, 0x0025, 0x0026, 0x0027,
    0x0028, 0x0029, 0x002A, 0x002B, 0x002C, 0x002D, 0x002E, 0x002F,
    0x0030, 0x0031, 0x0032, 0x0033, 0x0034, 0x0035, 0x0036, 0x0037,
    0x0038, 0x0039, 0x003A, 0x003B, 0x003C, 0x003D, 0x003E, 0x003F,
    0x0040, 0x0041, 0x0042, 0x0043, 0x0044, 0x0045, 0x0046, 0x0047,
    0x0048, 0x0049, 0x004A, 0x004B, 0x004C, 0x004D, 0x004E, 0x004F,
    0x0050, 0x0051, 0x0052, 0x0053, 0x0054, 0x0055, 0x0056, 0x0057,
    0x0058, 0x0059, 0x005A, 0x005B, 0x005C, 0x005D, 0x005E, 0x005F,
    0x0060, 0x0061, 0x0062, 0x0063, 0x0064, 0x0065, 0x0066, 0x0067,
    0x0068, 0x0069, 0x006A, 0x006B, 0x006C, 0x006D, 0x006E, 0x006F,
    0x0070, 0x0071, 0x0072, 0x0073, 0x0074, 0x0075, 0x0076, 0x0077,
    0x0078, 0x0079, 0x007A, 0x007B, 0x007C, 0x007D, 0x007E, 0x2302,
    # 0x80-0x9F
    0x00C7, 0x00FC, 0x00E9, 0x00E2, 0x00E4, 0x00E0, 0x00E5, 0x00E7,
    0x00EA, 0x00EB, 0x00E8, 0x00EF, 0x00EE, 0x00EC, 0x00C4, 0x00C5,
    0x00C9, 0x00E6, 0x00C6, 0x00F4, 0x00F6, 0x00F2, 0x00FB, 0x00F9,
    0x00FF, 0x00D6, 0x00DC, 0x00A2, 0x00A3, 0x00A5, 0x20A7, 0x0192,
    # 0xA0-0xBF
    0x00E1, 0x00ED, 0x00F3, 0x00FA, 0x00F1, 0x00D1, 0x00AA, 0x00BA,
    0x00BF, 0x2310, 0x00AC, 0x00BD, 0x00BC, 0x00A1, 0x00AB, 0x00BB,
    0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x2561, 0x2562, 0x2556,
    0x2555, 0x2563, 0x2551, 0x2557, 0x255D, 0x255C, 0x255B, 0x2510,
    # 0xC0-0xDF
    0x2514, 0x2534, 0x252C, 0x251C, 0x2500, 0x253C, 0x255E, 0x255F,
    0x255A, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256C, 0x2567,
    0x2568, 0x2564, 0x2565, 0x2559, 0x2558, 0x2552, 0x2553, 0x256B,
    0x256A, 0x2518, 0x250C, 0x2588, 0x2584, 0x258C, 0x2590, 0x2580,
    # 0xE0-0xFF
    0x03B1, 0x00DF, 0x0393, 0x03C0, 0x03A3, 0x03C3, 0x00B5, 0x03C4,
    0x03A6, 0x0398, 0x03A9, 0x03B4, 0x221E, 0x03C6, 0x03B5, 0x2229,
    0x2261, 0x00B1, 0x2265, 0x2264, 0x2320, 0x2321, 0x00F7, 0x2248,
    0x00B0, 0x00B7, 0x2219, 0x221A, 0x207F, 0x00B2, 0x25A0, 0x00A0,
]
assert len(CP437_TO_UNICODE) == 256

# Hand-crafted 8x16 bitmaps for glyphs missing from the PSF font.
# Each entry: list of 16 ints (row bitmaps, MSB = leftmost pixel).
HAND_CRAFTED = {
    # U+25BA ► (right-pointing triangle, CP437 #16)
    0x25BA: [0x00,0x00,0x10,0x30,0x70,0xF0,0xF8,0xFC,0xF8,0xF0,0x70,0x30,0x10,0x00,0x00,0x00],
    # U+25C4 ◄ (left-pointing triangle, CP437 #17)
    0x25C4: [0x00,0x00,0x08,0x0C,0x0E,0x0F,0x1F,0x3F,0x1F,0x0F,0x0E,0x0C,0x08,0x00,0x00,0x00],
    # U+25D8 ◘ (inverse bullet, CP437 #8)
    0x25D8: [0x00,0x7E,0x7E,0x66,0x5A,0x5A,0x66,0x42,0x66,0x5A,0x5A,0x66,0x7E,0x7E,0x00,0x00],
    # U+25D9 ◙ (inverse white circle, CP437 #10)
    0x25D9: [0x00,0x3C,0x7E,0x5A,0x5A,0xBD,0xBD,0xBD,0xBD,0x5A,0x5A,0x7E,0x3C,0x00,0x00,0x00],
    # U+21A8 ↨ (up down arrow with base, CP437 #23)
    0x21A8: [0x00,0x18,0x3C,0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x7E,0x3C,0x18,0xFF,0xFF,0x00],
    # U+221F ∟ (right angle, CP437 #28)
    0x221F: [0x00,0x00,0x00,0x00,0x00,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x3E,0x3E,0x00,0x00],
    # U+2194 ↔ (left right arrow, CP437 #29)
    0x2194: [0x00,0x00,0x00,0x08,0x0C,0xFE,0xFF,0xFE,0x0C,0x08,0x00,0x00,0x00,0x00,0x00,0x00],
    # U+25AC ▬ (black rectangle, CP437 #22)
    0x25AC: [0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,0x00,0x00],
    # U+203C ‼ (double exclamation, CP437 #19)
    0x203C: [0x00,0x36,0x36,0x36,0x36,0x36,0x36,0x36,0x00,0x36,0x36,0x00,0x00,0x00,0x00,0x00],
    # U+2302 ⌂ (house, CP437 #127)
    0x2302: [0x00,0x00,0x18,0x3C,0x7E,0xFF,0xDB,0xDB,0xFF,0xC3,0xC3,0xC3,0xC3,0x00,0x00,0x00],
    # U+263C ☼ (sun, CP437 #15)
    0x263C: [0x00,0x24,0x18,0xDB,0x7E,0xE7,0xE7,0xFF,0xE7,0xE7,0x7E,0xDB,0x18,0x24,0x00,0x00],
    # U+25CB ○ (white circle, CP437 #9)
    0x25CB: [0x00,0x00,0x00,0x3C,0x42,0x81,0x81,0x81,0x81,0x42,0x3C,0x00,0x00,0x00,0x00,0x00],
    # U+2640 ♀ (female, CP437 #12)
    0x2640: [0x00,0x00,0x1C,0x22,0x41,0x41,0x22,0x1C,0x08,0x1C,0x08,0x08,0x00,0x00,0x00,0x00],
    # U+263B ☻ (black smiley, CP437 #2)
    0x263B: [0x00,0x00,0x3C,0x7E,0xC3,0xDB,0xDB,0xFF,0xDB,0xC3,0x7E,0x3C,0x00,0x00,0x00,0x00],
    # U+263A ☺ (white smiley, CP437 #1)
    0x263A: [0x00,0x00,0x3C,0x42,0xA5,0x81,0xA5,0x99,0x81,0x42,0x3C,0x00,0x00,0x00,0x00,0x00],
    # U+2665 ♥ (heart, CP437 #3)
    0x2665: [0x00,0x00,0x6C,0xFE,0xFE,0xFE,0x7C,0x38,0x10,0x00,0x00,0x00,0x00,0x00,0x00,0x00],
    # U+2663 ♣ (club, CP437 #5)
    0x2663: [0x00,0x00,0x18,0x18,0x7E,0xFF,0xFF,0xFF,0xFF,0x7E,0x18,0x3C,0x18,0x00,0x00,0x00],
    # U+2660 ♠ (spade, CP437 #6)
    0x2660: [0x00,0x00,0x10,0x38,0x7C,0xFE,0xFF,0xFF,0xFF,0x7C,0x10,0x38,0x10,0x00,0x00,0x00],
    # U+2022 • (bullet, CP437 #7)
    0x2022: [0x00,0x00,0x00,0x00,0x00,0x18,0x3C,0x3C,0x18,0x00,0x00,0x00,0x00,0x00,0x00,0x00],
    # U+2642 ♂ (male, CP437 #11)
    0x2642: [0x00,0x0E,0x1E,0x12,0x0E,0x49,0x22,0x14,0x08,0x14,0x22,0x00,0x00,0x00,0x00,0x00],
    # U+266A ♪ (eighth note, CP437 #13)
    0x266A: [0x00,0x00,0x04,0x0E,0x0E,0x0C,0x08,0x18,0x38,0x30,0x00,0x00,0x00,0x00,0x00,0x00],
    # U+266B ♫ (beamed eighth notes, CP437 #14)
    0x266B: [0x00,0x00,0x0C,0x1E,0x1E,0x1C,0x18,0x38,0x78,0x70,0x00,0x00,0x00,0x00,0x00,0x00],
    # U+20A7 ₧ (peseta sign, CP437 #0x9E)
    0x20A7: [0x00,0xF2,0x9A,0xF2,0x92,0x92,0x12,0x12,0x12,0x12,0x12,0x12,0x00,0x00,0x00,0x00],
    # U+2310 ⌐ (not sign, CP437 #0xA9)
    0x2310: [0x00,0x00,0x00,0x00,0x00,0xFE,0x06,0x06,0x06,0x00,0x00,0x00,0x00,0x00,0x00,0x00],
    # U+2561 ╡ and other double-line box chars – use simple substitutes
}

def read_psf1(path):
    """Read PSF1 font, return (glyph_data_dict: {unicode: bytes(16)}, height)."""
    with gzip.open(path, 'rb') as f:
        data = f.read()
    assert data[0] == 0x36 and data[1] == 0x04, "Not PSF1"
    mode = data[2]
    height = data[3]
    nglyphs = 512 if (mode & 1) else 256
    glyphs_raw = data[4:4 + nglyphs * height]
    glyphs = [bytes(glyphs_raw[i*height:(i+1)*height]) for i in range(nglyphs)]

    glyph_by_unicode = {}
    if mode & 2:
        utab = data[4 + nglyphs * height:]
        i = 0; g = 0
        while i < len(utab) and g < nglyphs:
            if i + 1 < len(utab) and utab[i] == 0xFF and utab[i+1] == 0xFF:
                g += 1; i += 2
            elif utab[i] == 0xFF:
                g += 1; i += 1
            else:
                cp = utab[i] | (utab[i+1] << 8)
                glyph_by_unicode[cp] = glyphs[g]
                i += 2
    else:
        # No unicode table: assume glyphs are in order 0..nglyphs-1
        for g in range(nglyphs):
            glyph_by_unicode[g] = glyphs[g]

    return glyph_by_unicode, height

def build_cp437_atlas(font_paths):
    """Build 256-entry glyph array in CP437 order from multiple PSF fonts."""
    # Merge glyph databases (first font wins)
    glyph_db = {}
    for path in font_paths:
        try:
            db, h = read_psf1(path)
            for cp, g in db.items():
                if cp not in glyph_db:
                    glyph_db[cp] = g
            print(f"Loaded {len(db)} glyphs from {os.path.basename(path)}")
        except Exception as e:
            print(f"Warning: could not load {path}: {e}")

    # Add hand-crafted glyphs for anything still missing
    for uni, rows in HAND_CRAFTED.items():
        if uni not in glyph_db:
            glyph_db[uni] = bytes(rows)

    # Build CP437-indexed atlas
    atlas = []
    blank = bytes(16)
    missing = []
    for cp437, uni in enumerate(CP437_TO_UNICODE):
        if uni in glyph_db:
            atlas.append(glyph_db[uni])
        else:
            atlas.append(blank)
            missing.append((cp437, uni))

    if missing:
        print(f"Warning: {len(missing)} glyphs missing (using blank):")
        for cp437, uni in missing[:10]:
            print(f"  CP437 #{cp437} U+{uni:04X}")

    return atlas

def write_header(atlas, out_path):
    lines = [
        "// Auto-generated by generate_font.py — DO NOT EDIT",
        "// CP437 8x16 bitmap font atlas.",
        "// FONT_8X16[i] = 16 bytes for CP437 character i.",
        "// Each byte is a row; bit 7 = leftmost pixel.",
        "#pragma once",
        "#include <cstdint>",
        "",
        "static const uint8_t FONT_8X16[256][16] = {",
    ]
    for i, glyph in enumerate(atlas):
        hex_bytes = ", ".join(f"0x{b:02X}" for b in glyph)
        comment = f"/* CP437 #{i:3d} U+{CP437_TO_UNICODE[i]:04X} */"
        lines.append(f"    {{{hex_bytes}}}, {comment}")
    lines += ["};", ""]
    with open(out_path, "w") as f:
        f.write("\n".join(lines))
    print(f"Written: {out_path}")

def load_otb_font(path):
    """Load glyph bitmaps from an OTB (OpenType Bitmap) font using fonttools.
    Returns a list of 256 bytes(16) in CP437 order, or None on failure."""
    try:
        from fontTools.ttLib import TTFont
    except ImportError:
        print("fonttools not available (pip install fonttools) — skipping OTB.")
        return None

    try:
        font = TTFont(path)
    except Exception as e:
        print(f"Could not open OTB font {path}: {e}")
        return None

    if 'EBDT' not in font or 'EBLC' not in font:
        print(f"{path}: no EBDT/EBLC tables — not a bitmap font.")
        return None

    cmap = font.getBestCmap()
    if not cmap:
        print(f"{path}: no usable cmap table.")
        return None

    eblc = font['EBLC']
    ebdt = font['EBDT']

    # Pick the strike whose ppemY is closest to 16.
    best_idx = 0
    best_diff = 9999
    for i, strike in enumerate(eblc.strikes):
        diff = abs(strike.bitmapSizeTable.ppemY - 16)
        if diff < best_diff:
            best_diff = diff
            best_idx = i

    strike_data = ebdt.strikeData[best_idx]
    ppem_y = eblc.strikes[best_idx].bitmapSizeTable.ppemY
    print(f"OTB: using strike ppemY={ppem_y} (index {best_idx})")

    def extract_rows(bm_obj, target_rows=16):
        """Pull 'target_rows' bytes (one per pixel row, MSB=left) from an EBDT bitmap.

        Format 5 (shared metrics) has no per-glyph metrics object — imageData is
        just the raw row bytes.  For an 8-wide glyph that is 1 byte per row.
        """
        raw = bm_obj.imageData

        # Try to read per-glyph dimensions (formats 1-4, 6-9).
        # Format 5 (shared metrics) raises AttributeError — that's fine, we
        # fall through to treating imageData as one-byte-per-row directly.
        try:
            m = bm_obj.metrics
            height = m.height
            width  = m.width
            bytes_per_row = (width + 7) // 8
            rows = [raw[r * bytes_per_row] if r * bytes_per_row < len(raw) else 0
                    for r in range(height)]
        except (AttributeError, Exception):
            # Format 5 / shared metrics: imageData is already packed rows.
            rows = list(raw)

        rows = rows[:target_rows]
        while len(rows) < target_rows:
            rows.append(0)
        return bytes(rows)

    blank   = bytes(16)
    atlas   = []
    missing = []

    for cp437, uni in enumerate(CP437_TO_UNICODE):
        glyph_name = cmap.get(uni)
        if glyph_name is not None:
            bm = strike_data.get(glyph_name)
            if bm is not None:
                atlas.append(extract_rows(bm))
                continue
        atlas.append(blank)
        missing.append((cp437, uni))

    if missing:
        print(f"OTB: {len(missing)} glyphs missing (blank substituted):")
        for cp437, uni in missing[:10]:
            print(f"  CP437 #{cp437} U+{uni:04X}")

    print(f"Loaded OTB font from {os.path.basename(path)}")
    return atlas


def load_raw_vga_font(path):
    """Load a raw 4096-byte IBM VGA 8x16 font binary (CP437-indexed, no Unicode table).
    Returns a list of 256 bytes(16) glyphs, or None if the file is missing/wrong size."""
    try:
        with open(path, "rb") as f:
            raw = f.read()
        if len(raw) != 4096:
            print(f"Warning: {path} is {len(raw)} bytes, expected 4096 — ignoring.")
            return None
        atlas = [raw[i*16:(i+1)*16] for i in range(256)]
        print(f"Loaded IBM VGA 8x16 font from {os.path.basename(path)}")
        return atlas
    except FileNotFoundError:
        return None


if __name__ == "__main__":
    script_dir = os.path.dirname(os.path.abspath(__file__))
    src_dir = os.path.join(script_dir, "..", "src")
    out_path = os.path.join(src_dir, "font_data.hpp")

    # Priority 1: OTB bitmap font (VileR's pack or similar).
    # Drop any .otb file from the Ultimate Oldschool PC Font Pack into assets/.
    atlas = None
    for fname in os.listdir(script_dir):
        if fname.lower().endswith('.otb'):
            atlas = load_otb_font(os.path.join(script_dir, fname))
            if atlas is not None:
                break

    # Priority 2: raw 4096-byte IBM VGA binary, CP437-indexed.
    if atlas is None:
        raw_font_path = os.path.join(script_dir, "vga8x16.fnt")
        atlas = load_raw_vga_font(raw_font_path)

    # Priority 3: PSF Linux console fonts (glyphs may differ from IBM VGA).
    if atlas is None:
        print("Falling back to PSF fonts — glyphs may differ from IBM VGA originals.")
        font_paths = [
            "/usr/share/consolefonts/FullGreek-VGA16.psf.gz",
            "/usr/share/consolefonts/Vietnamese-Terminus16.psf.gz",
            "/usr/share/consolefonts/Lat15-Fixed16.psf.gz",
        ]
        atlas = build_cp437_atlas(font_paths)

    write_header(atlas, out_path)
    print("Done.")
