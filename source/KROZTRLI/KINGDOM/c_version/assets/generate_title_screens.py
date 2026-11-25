#!/usr/bin/env python3
"""
Extract each Kroz game's title-sequence screens from its Pascal `Title`
procedure and write src/title_screens_data.hpp:

  - the logo splash (Kingdom, Caverns, Dungeons, Lost Adventures; the Super
    Kroz games have none), with the cells the original redraws in a random
    colour every frame marked as such;
  - the main menu screen ("Begin your descent into Kroz...", Instructions,
    Marketing, Story, Original games, About the author);
  - every page each menu choice shows, split at its
    Flash(x,25,'Press any key...') prompts.

The screens are produced by running the Pascal drawing code (gotoxy, col,
bak, clrscr, window, write/writeln, for-loops of write, Flash) against a
virtual 80x25 CP437 text screen, so the C++ side just paints the result.

Usage:  python3 generate_title_screens.py
"""

import os
import re
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
SRC_DIR    = os.path.normpath(os.path.join(SCRIPT_DIR, "..", "src"))
ROOT       = os.path.normpath(os.path.join(SCRIPT_DIR, "..", "..", "..", ".."))  # source/
OUT_PATH   = os.path.join(SRC_DIR, "title_screens_data.hpp")

# game key -> (file with procedure Title, files with the character constants)
GAMES = {
    "kingdom":   ("KROZTRLI/KINGDOM/KINGDOM3.INC", ["KROZTRLI/KINGDOM/KINGDOM1.INC"]),
    "caverns":   ("KROZTRLI/CAVERNS/CAVERNS3.INC", ["KROZTRLI/CAVERNS/CAVERNS1.INC"]),
    "dungeons":  ("KROZTRLI/DUNGEON/DUNGEON3.INC", ["KROZTRLI/DUNGEON/DUNGEON1.INC"]),
    "return":    ("SUPERKZ/RETURN/RETURN.TIT",     ["SUPERKZ/RETURN/RETURN.PAS"]),
    "temple":    ("SUPERKZ/TEMPLE/TEMPLE.TIT",     ["SUPERKZ/TEMPLE/TEMPLE.PAS"]),
    "crusade":   ("SUPERKZ/FINAL/CRUSADE.TIT",     ["SUPERKZ/FINAL/CRUSADE.PAS"]),
    "lost":      ("LOSTKROZ/MASTER/LOST3.TIT",     ["LOSTKROZ/MASTER/LOST1.LEV"]),
    "lost_demo": ("ADVKROZ/DEMO/LOST3D.TIT",       ["ADVKROZ/DEMO/LOST1D.LEV"]),
}

LICENSE = open(os.path.join(SRC_DIR, "level_set.hpp"), encoding="utf-8").read().split("\n\n\n")[0] \
    if os.path.exists(os.path.join(SRC_DIR, "level_set.hpp")) else ""

RANDOM = -1          # colour chosen at random each frame

# ─── Source helpers ──────────────────────────────────────────────────────────
def read_src(path):
    with open(os.path.join(ROOT, path), "rb") as f:
        t = f.read().decode("latin-1").replace("\r\n", "\n").replace("\r", "\n")
    out, i, n = [], 0, len(t)
    while i < n:                                 # strip comments outside strings
        c = t[i]
        if c == "'":
            j = i + 1
            while j < n and not (t[j] == "'" and (j + 1 >= n or t[j + 1] != "'")):
                j += 2 if t[j] == "'" else 1
            out.append(t[i:j + 1]); i = j + 1
        elif c == "{":
            j = t.find("}", i + 1); i = n if j < 0 else j + 1; out.append(" ")
        elif t.startswith("(*", i):
            j = t.find("*)", i + 2); i = n if j < 0 else j + 2; out.append(" ")
        else:
            out.append(c); i += 1
    return "".join(out)

def char_constants(paths):
    consts = {}
    for p in paths:
        t = read_src(p)
        for m in re.finditer(r"(?m)^\s*([A-Za-z_]\w*)\s*=\s*#(\d+)\s*;", t):
            consts.setdefault(m.group(1).lower(), chr(int(m.group(2))))
        for m in re.finditer(r"(?m)^\s*([A-Za-z_]\w*)\s*=\s*'((?:[^']|'')*)'\s*;", t):
            consts.setdefault(m.group(1).lower(), m.group(2).replace("''", "'"))
    return consts

# ─── Tokenizer / parser (just enough Pascal) ─────────────────────────────────
TOKEN = re.compile(r"""
    (?P<str>'(?:[^']|'')*') | (?P<char>\#\d+) | (?P<num>\d+) |
    (?P<id>[A-Za-z_]\w*) | (?P<op>:=|\.\.|<>|<=|>=|[-+*/(),;:=<>\[\]\.])
""", re.X)

def tokenize(text):
    toks, pos = [], 0
    while pos < len(text):
        if text[pos].isspace(): pos += 1; continue
        m = TOKEN.match(text, pos)
        if not m: raise SyntaxError("bad char %r at %d" % (text[pos], pos))
        kind = m.lastgroup; val = m.group(0)
        if kind == "id": val = val.lower()
        toks.append((kind, val)); pos = m.end()
    return toks

class Parser:
    def __init__(self, toks): self.t, self.i = toks, 0
    def peek(self, k=0): return self.t[self.i + k] if self.i + k < len(self.t) else (None, None)
    def take(self): tok = self.peek(); self.i += 1; return tok
    def accept(self, v):
        if self.peek()[1] == v: self.i += 1; return True
        return False
    def expect(self, v):
        if not self.accept(v): raise SyntaxError("expected %r got %r" % (v, self.peek()))

    def stmts(self, enders):
        out = []
        while self.peek()[1] not in enders and self.peek()[0] is not None:
            if self.accept(";"): continue
            out.append(self.stmt())
        return out

    def expr(self, stop=(";", "end", "else", "until", "then", "do", "of", "to", "downto")):
        """Raw token list up to a stopper at depth 0."""
        out, depth = [], 0
        while True:
            k, v = self.peek()
            if k is None: break
            if depth == 0 and (v in stop or (v == "," )): break
            if v in ("(", "["): depth += 1
            if v in (")", "]"):
                if depth == 0: break
                depth -= 1
            out.append(self.take())
        return out

    def stmt(self):
        k, v = self.peek()
        if v == "begin":
            self.take(); body = self.stmts(("end",)); self.expect("end"); return ("block", body)
        if v == "repeat":
            self.take(); body = self.stmts(("until",)); self.expect("until")
            return ("repeat", body, self.expr())
        if v == "for":
            self.take(); var = self.take()[1]; self.expect(":=")
            a = self.expr(); direction = self.take()[1]; b = self.expr(); self.expect("do")
            return ("for", var, a, direction, b, self.stmt())
        if v == "if":
            self.take(); cond = self.expr(); self.expect("then")
            then = self.stmt() if self.peek()[1] not in (";", "else") else ("block", [])
            els = None
            if self.accept("else"): els = self.stmt()
            return ("if", cond, then, els)
        if v == "while":
            self.take(); cond = self.expr(); self.expect("do"); return ("while", cond, self.stmt())
        if v == "case":
            self.take(); sel = self.expr(); self.expect("of")
            branches, default = [], None
            while not self.accept("end"):
                if self.accept(";"): continue
                if self.accept("else"):
                    default = self.stmts(("end",)); self.expect("end"); break
                labels = []
                while True:
                    labels.append(self.take())
                    if self.accept(","): continue
                    self.expect(":"); break
                branches.append((labels, self.stmt()))
            return ("case", sel, branches, default)
        if v == "goto":
            self.take(); return ("goto", self.take()[1])
        if k == "id" and self.peek(1)[1] == ":" and self.peek(2)[1] != "=":
            self.take(); self.take(); return ("label", v, self.stmt())
        # call or assignment
        name = self.take()[1]
        if self.accept(":="):
            return ("assign", name, self.expr())
        args = []
        if self.accept("("):
            while not self.accept(")"):
                args.append(self.expr(stop=(",",)))
                self.accept(",")
        return ("call", name, args)

# ─── Virtual text screen ─────────────────────────────────────────────────────
class Screen:
    def __init__(self):
        self.cells = [[(" ", 7, 0) for _ in range(81)] for _ in range(26)]
        self.fg, self.bg = 7, 0
        self.win = (1, 1, 80, 25)
        self.x, self.y = 1, 1                    # absolute
    def clrscr(self):
        x1, y1, x2, y2 = self.win
        for y in range(y1, y2 + 1):
            for x in range(x1, x2 + 1):
                self.cells[y][x] = (" ", self.fg if self.fg != RANDOM else 7, self.bg)
        self.x, self.y = x1, y1
    def gotoxy(self, x, y):
        x1, y1, x2, y2 = self.win
        self.x, self.y = x1 + x - 1, y1 + y - 1
    def where(self):
        x1, y1, _, _ = self.win
        return self.x - x1 + 1, self.y - y1 + 1
    def newline(self):
        x1, y1, x2, y2 = self.win
        self.x = x1; self.y += 1
        if self.y > y2:                          # scroll the window up
            for y in range(y1, y2):
                for x in range(x1, x2 + 1):
                    self.cells[y][x] = self.cells[y + 1][x]
            for x in range(x1, x2 + 1):
                self.cells[y2][x] = (" ", 7, self.bg)
            self.y = y2
    def write(self, s):
        x1, y1, x2, y2 = self.win
        for ch in s:
            if self.x > x2: self.newline()
            if 1 <= self.y <= 25:
                self.cells[self.y][self.x] = (ch, self.fg, self.bg)
            self.x += 1

# ─── Interpreter ─────────────────────────────────────────────────────────────
class Snap:
    def __init__(self, screen, prompt=None):
        self.cells = [row[:] for row in screen.cells]
        self.prompt = prompt                     # (x, text) flashed on row 25

class Run:
    def __init__(self, consts, warn):
        self.consts, self.warn = consts, warn
        self.scr = Screen()
        self.snaps = []
        self.vars = {}

    def value(self, toks):
        """Evaluate an integer expression (RANDOM if it uses random())."""
        if any(v == "random" for _, v in toks): return RANDOM
        expr = []
        for k, v in toks:
            if k == "num": expr.append(v)
            elif v == "wherex": expr.append(str(self.scr.where()[0]))
            elif v == "wherey": expr.append(str(self.scr.where()[1]))
            elif v == "div": expr.append("//")
            elif v in "+-*()": expr.append(v)
            elif k == "id" and v in self.vars: expr.append(str(self.vars[v]))
            else: raise ValueError("can't evaluate %r" % (toks,))
        return int(eval("".join(expr)))          # trusted: digits and + - * //

    def text(self, toks):
        """Evaluate a write() argument to a string."""
        out = []
        toks = [t for t in toks]
        if any(v == ":" for _, v in toks):       # x:2 width formatting
            i = [v for _, v in toks].index(":")
            val = self.value(toks[:i]); width = self.value(toks[i + 1:])
            return str(val).rjust(width)
        for k, v in toks:
            if k == "str": out.append(v[1:-1].replace("''", "'"))
            elif k == "char": out.append(chr(int(v[1:])))
            elif v == "+": pass
            elif k == "id" and v in self.consts: out.append(self.consts[v])
            elif k == "id" and v in self.vars: out.append(str(self.vars[v]))
            elif k == "num": out.append(v)
            else: raise ValueError("can't print %r" % (toks,))
        return "".join(out)

    def exec(self, s):
        kind = s[0]
        if kind == "block":
            for x in s[1]: self.exec(x)
        elif kind == "label":
            self.exec(s[2])
        elif kind == "for":
            _, var, a, d, b, body = s
            if not self.draws(body): return       # sound/delay loops
            lo, hi = self.value(a), self.value(b)
            rng = range(lo, hi + 1) if d == "to" else range(lo, hi - 1, -1)
            for i in rng:
                self.vars[var] = i; self.exec(body)
        elif kind == "call":
            self.call(s[1], s[2])
        elif kind in ("assign", "goto"):
            pass
        elif kind in ("if", "repeat", "while", "case"):
            if self.draws(s): self.warn("skipped %s that draws" % kind)
        else:
            self.warn("unknown statement %r" % (s,))

    def draws(self, s):
        if isinstance(s, tuple):
            if s[0] == "call" and s[1] in ("write", "writeln", "gotoxy", "clrscr", "flash", "print"):
                return True
            return any(self.draws(x) for x in s[1:])
        if isinstance(s, list): return any(self.draws(x) for x in s)
        return False

    def call(self, name, args):
        scr = self.scr
        if name == "col":
            v = self.value(args[0]); scr.fg = v if v == RANDOM else v & 15
        elif name == "bak":
            scr.bg = self.value(args[0]) & 7
        elif name == "clrscr":
            scr.clrscr()
        elif name == "gotoxy":
            scr.gotoxy(self.value(args[0]), self.value(args[1]))
        elif name == "window":
            x1, y1, x2, y2 = (self.value(a) for a in args)
            scr.win = (x1, y1, x2, y2); scr.x, scr.y = x1, y1
        elif name in ("write", "writeln"):
            for a in args: scr.write(self.text(a))
            if name == "writeln": scr.newline()
        elif name == "print":                    # print(x,y,msg)
            scr.gotoxy(self.value(args[0]), self.value(args[1])); scr.write(self.text(args[2]))
        elif name == "flash":
            self.snaps.append(Snap(scr, (self.value(args[0]), self.text(args[2]))))
        elif name in ("delay", "sound", "nosound", "clearkeys", "cur", "bor", "read",
                      "restore_border", "readln", "play"):
            pass
        else:
            self.warn("unknown call %s" % name)

def snapshot(run):
    return Snap(run.scr)

# ─── Title procedure → logo / menu / pages ───────────────────────────────────
def find_title(text):
    starts = [m.end() for m in re.finditer(r"(?im)^\s*procedure\s+Title\s*;", text)]
    for st in reversed(starts):
        b = re.search(r"(?i)\bbegin\b", text[st:])
        if re.search(r"(?im)^\s*procedure\s", text[st:st + b.start()]): continue
        return text[st + b.start():]
    raise ValueError("no Title")

def contains_text(s, needle):
    if isinstance(s, tuple):
        if s[0] == "call":
            return any(needle in v for a in s[2] for k, v in a if k == "str")
        return any(contains_text(x, needle) for x in s[1:])
    if isinstance(s, list): return any(contains_text(x, needle) for x in s)
    return False

def extract(key, warnings):
    title_path, const_paths = GAMES[key]
    consts = char_constants(const_paths + [title_path])
    text = find_title(read_src(title_path))
    p = Parser(tokenize(text))
    p.expect("begin")
    body = p.stmts(("end",))
    warn = lambda m: warnings.append("%s: %s" % (key, m))

    # Logo: a `repeat ... until keypressed` before the story screen.
    logo = None
    story_idx = next(i for i, s in enumerate(body) if contains_text(s, "Created by Scott Miller"))
    for i, s in enumerate(body[:story_idx]):
        if s[0] == "repeat":
            run = Run(consts, warn)
            for x in body[:i]: run.exec(x)
            for x in s[1]:
                if x[0] == "call" and x[1] == "col" and any(v == "random" for _, v in x[2][0]):
                    run.scr.fg = RANDOM
                else:
                    run.exec(x)
            logo = snapshot(run)
            break

    # Menu: `repeat <menu> read(kbd,ch) ... case upcase(ch) of ... until StartGame`
    loop = next(s for s in body if s[0] == "repeat" and any(v == "startgame" for _, v in s[2]))
    lbody = loop[1]
    read_i = next(i for i, s in enumerate(lbody) if s[0] == "call" and s[1] == "read")
    run = Run(consts, warn)
    for x in lbody[:read_i]: run.exec(x)
    menu = snapshot(run)
    mixup = any(s[0] == "if" and contains_mixup(s) for s in lbody)

    items = []
    case = next(s for s in lbody if s[0] == "case")
    for labels, stmt in case[2]:
        chars = [v[1:-1].upper() for k, v in labels if k == "str"]
        if contains_assign(stmt, "startgame"):
            continue                              # B: begin the game
        run = Run(consts, warn)
        run.scr.cells = [row[:] for row in menu.cells]
        run.exec(stmt)
        if not run.snaps:
            warn("menu item %s has no pages" % chars); continue
        items.append((chars, run.snaps))
    return dict(logo=logo, menu=menu, items=items, mixup=mixup)

def contains_mixup(s):
    if isinstance(s, tuple):
        if s[0] == "assign" and s[1] == "mixup": return True
        return any(contains_mixup(x) for x in s[1:])
    if isinstance(s, list): return any(contains_mixup(x) for x in s)
    return False

def contains_assign(s, var):
    if isinstance(s, tuple):
        if s[0] == "assign" and s[1] == var and any(v == "true" for _, v in s[2]): return True
        if s[0] == "label": return contains_assign(s[2], var)
        return any(contains_assign(x, var) for x in s[1:])
    if isinstance(s, list): return any(contains_assign(x, var) for x in s)
    return False

# ─── C++ output ──────────────────────────────────────────────────────────────
def c_str(s):
    out = []
    for ch in s:
        o = ord(ch)
        if ch in '\\"': out.append("\\" + ch)
        elif 32 <= o < 127: out.append(ch)
        else: out.append('\\x%02X""' % o)
    return '"' + "".join(out) + '"'

def page_runs(cells):
    """Background colour (most common) + runs of cells that differ from a
    blank in that colour."""
    from collections import Counter
    bgc = Counter(c[2] for y in range(1, 26) for c in cells[y][1:81]).most_common(1)[0][0]
    runs = []
    for y in range(1, 26):
        x = 1
        while x <= 80:
            ch, fg, bg = cells[y][x]
            if ch == " " and bg == bgc:
                x += 1; continue
            start, txt = x, []
            while x <= 80:
                c2, f2, b2 = cells[y][x]
                if (f2, b2) != (fg, bg) and not (c2 == " " and b2 == bg): break
                if c2 == " " and b2 == bgc and bg == bgc:
                    # stop at a long gap of background
                    if all(cells[y][k][0] == " " and cells[y][k][2] == bgc
                           for k in range(x, min(x + 3, 81))): break
                txt.append(c2); x += 1
            runs.append((start, y, fg, bg, "".join(txt).rstrip(" ") if bg == bgc else "".join(txt)))
    return bgc, [r for r in runs if r[4]]

def emit_page(name, snap, L):
    bgc, runs = page_runs(snap.cells)
    L.append("static const TitleRun %s_runs[] = {" % name)
    for x, y, fg, bg, txt in runs:
        rnd = "true" if fg == RANDOM else "false"
        L.append("    {%d, %d, %d, %d, %s, %s}," % (x, y, 7 if fg == RANDOM else fg, bg, rnd, c_str(txt)))
    L.append("};")
    px, ptxt = snap.prompt if snap.prompt else (0, None)
    return "{%d, %s_runs, (int)(sizeof %s_runs / sizeof %s_runs[0]), %d, %s}" % (
        bgc, name, name, name, px, c_str(ptxt) if ptxt else "nullptr")

def main():
    warnings, L = [], []
    L += [LICENSE, "", "",
          "// Auto-generated by generate_title_screens.py — DO NOT EDIT",
          "// Title-sequence screens (logo, menu, menu pages) for each Kroz game,",
          "// rendered from the original Pascal Title procedures.",
          "#pragma once",
          '#include "title_screens.hpp"',
          ""]
    sets = []
    for key in GAMES:
        g = extract(key, warnings)
        logo = emit_page("%s_logo" % key, g["logo"], L) if g["logo"] else None
        menu = emit_page("%s_menu" % key, g["menu"], L)
        item_defs = []
        for n, (chars, snaps) in enumerate(g["items"]):
            pages = [emit_page("%s_item%d_p%d" % (key, n, i), s, L) for i, s in enumerate(snaps)]
            L.append("static const TitlePage %s_item%d_pages[] = {" % (key, n))
            L += ["    %s," % pg for pg in pages]
            L.append("};")
            item_defs.append("{%s, %s_item%d_pages, %d}" % (c_str("".join(chars)), key, n, len(pages)))
        L.append("static const TitlePage %s_logo_page = %s;" % (key, logo or "{}"))
        L.append("static const TitlePage %s_menu_page = %s;" % (key, menu))
        L.append("static const TitleMenuItem %s_items[] = {" % key)
        L += ["    %s," % d for d in item_defs]
        L.append("};")
        sets.append('    {"%s", %s, &%s_menu_page, %s_items, %d, %s},' % (
            key, "&%s_logo_page" % key if logo else "nullptr", key, key, len(item_defs),
            "true" if g["mixup"] else "false"))
        print("%-9s logo=%s menu items=%s mixup=%s" % (
            key, "yes" if logo else "no ", ["%s:%dp" % ("".join(c), len(s)) for c, s in g["items"]], g["mixup"]))
        L.append("")
    L.append("static const TitleScreens TITLE_SCREENS[] = {")
    L += sets
    L.append("};")
    L.append("")
    with open(OUT_PATH, "w", encoding="utf-8") as f:
        f.write("\n".join(L))
    for w in warnings: print("    note:", w)
    print("Written:", OUT_PATH)

if __name__ == "__main__":
    main()
