// ui.hpp — HUD, text output, border (ports of KINGDOM1.INC / KINGDOM4.INC)
#pragma once
#include <cstdint>
#include <cstdint>

// ─── Text output (replaces Pascal print / gotoxy+write) ─────────────────────
void ui_print(int x, int y, const char* msg, uint8_t fg, uint8_t bg);
void ui_print_num(int y, int32_t num);  // HUD column number (cols 69-77)

// ─── Flash message — cycles colors until a key is pressed ───────────────────
void flash(int x, int y, const char* msg);

// ─── Playfield border ────────────────────────────────────────────────────────
void border();
void restore_border();  // redraws only the bottom line

// ─── Right-panel HUD ─────────────────────────────────────────────────────────
void update_info();   // refresh score, level, gems, whips, teleports, keys
void draw_hud_labels(); // draw the static label text (Score, Level, etc.)

// ─── Title / difficulty-selection screen (port of Title() from KINGDOM3.INC) ──
// Clears the screen, shows the intro text and difficulty prompt, flashes the
// title bar until the player presses N/E/A/X/Space/Enter, then sets Difficulty.
void title_screen();

// ─── Screen initialization (port of Init_Screen from KINGDOM4.INC) ───────────
// Sets all game state for a new game. Does NOT call Level1() or display playfield.
void init_screen();
