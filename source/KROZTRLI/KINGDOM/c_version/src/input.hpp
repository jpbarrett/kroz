// input.hpp — keyboard input (port of KINGDOM4.INC GetKey)
// Returns the same byte keycodes the Pascal code used so the rest of the
// game logic can be ported without changing the switch/case values.
#pragma once
#include <cstdint>
#include <SDL2/SDL.h>

// ─── Pascal keycode values (returned by get_key) ────────────────────────────
// Movement (same as Pascal ord(extendedKey)+100)
static constexpr uint8_t KEY_NW    = 171;
static constexpr uint8_t KEY_N     = 172;
static constexpr uint8_t KEY_NE    = 173;
static constexpr uint8_t KEY_W     = 175;
static constexpr uint8_t KEY_E     = 177;
static constexpr uint8_t KEY_SW    = 179;
static constexpr uint8_t KEY_S     = 180;
static constexpr uint8_t KEY_SE    = 181;
// Commands
static constexpr uint8_t KEY_PAUSE    = 80;
static constexpr uint8_t KEY_QUIT     = 81;
static constexpr uint8_t KEY_RESTORE  = 82;
static constexpr uint8_t KEY_SAVE     = 83;
static constexpr uint8_t KEY_TELEPORT = 84;
static constexpr uint8_t KEY_WHIP     = 87;
// Special (not in original; used internally for FoundSet toggle)
static constexpr uint8_t KEY_SHOW_FOUND  = 43;  // '+' reset descriptions
static constexpr uint8_t KEY_HIDE_FOUND  = 45;  // '-' suppress descriptions
static constexpr uint8_t KEY_CHEAT_STAIRS = 40; // '(' secret cheat
static constexpr uint8_t KEY_CHEAT_MAX    = 41; // ')' secret cheat
static constexpr uint8_t KEY_NONE = 0;

// ─── API ────────────────────────────────────────────────────────────────────

// Must be called once per frame (or frequently) to pump SDL events into the
// internal queue. Safe to call from the main thread only.
void input_pump();

// Returns true if there is at least one key waiting in the queue.
bool keypressed();

// Remove and return the next key from the queue.
// Returns KEY_NONE (0) if the queue is empty.
uint8_t get_key();

// Drain all pending keys from the queue.
void clear_keys();
