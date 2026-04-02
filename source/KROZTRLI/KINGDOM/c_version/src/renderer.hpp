// renderer.hpp — SDL2 text-mode renderer (80x25 grid, CP437 characters)
#pragma once
#include <SDL2/SDL.h>
#include <cstdint>

// ─── Screen geometry ────────────────────────────────────────────────────────
static constexpr int GLYPH_W  = 8;    // pixels per glyph (width)
static constexpr int GLYPH_H  = 16;   // pixels per glyph (height)
static constexpr int COLS     = 80;
static constexpr int ROWS     = 25;
static constexpr int SCALE    = 2;    // integer scale factor
static constexpr int WIN_W    = COLS * GLYPH_W * SCALE;  // 1280
static constexpr int WIN_H    = ROWS * GLYPH_H * SCALE;  // 800

// ─── CGA 16-color palette ───────────────────────────────────────────────────
// Index 0-7: standard CGA; 8-15: bright variants
extern const SDL_Color CGA_PALETTE[16];

// ─── Renderer lifecycle ─────────────────────────────────────────────────────
// Call once at startup; returns false on failure.
bool renderer_init(SDL_Window* window, SDL_Renderer* renderer);

// Release font texture; call before SDL_Quit.
void renderer_shutdown();

// ─── Drawing primitives ─────────────────────────────────────────────────────
// Draw a single text cell at screen column x, row y (both 1-indexed, Pascal style).
// ch  = CP437 character byte
// fg  = foreground color index (0-15)
// bg  = background color index (0-7)
void draw_cell(int x, int y, uint8_t ch, uint8_t fg, uint8_t bg);

// Fill a rectangular region with a solid background color (no glyph).
void draw_fill_rect(int x1, int y1, int x2, int y2, uint8_t bg);

// Write a null-terminated string starting at (x, y) with given colors.
void draw_string(int x, int y, const char* s, uint8_t fg, uint8_t bg);

// Present the current frame.
void renderer_present();

// Clear the entire screen to black.
void renderer_clear();

// ─── Active color state (mirrors Pascal textcolor/textbackground) ───────────
// These are set by the game logic so individual draw_cell calls can use defaults.
extern uint8_t g_fg;   // current foreground color (0-15)
extern uint8_t g_bg;   // current background color (0-7)
