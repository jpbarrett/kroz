// audio.hpp — PC speaker emulation via SDL2 square-wave synthesis
// Mirrors the Pascal sound()/nosound()/delay() interface so game logic
// procedures can be ported with minimal changes.
#pragma once
#include <cstdint>
#include <initializer_list>

// ─── Lifecycle ──────────────────────────────────────────────────────────────
// Call once after SDL_Init(SDL_INIT_AUDIO). Returns false on failure (audio
// will be silently disabled; the game still runs).
bool audio_init();
void audio_shutdown();

// ─── Core primitives (direct replacements for Pascal calls) ─────────────────
// Start playing a square wave at the given frequency (Hz). 0 = silence.
void sound(int freq);

// Stop all sound.
void nosound();

// Delay for the given number of milliseconds, pumping SDL events throughout
// so the window stays responsive during long sound effects.
void delay_ms(int ms);

// ─── Port of Pascal Play(Start, Stop, Speed) ────────────────────────────────
// Sweeps frequency from Start to Stop (inclusive), pausing Speed ms per step.
// KINGDOM1.INC lines 549-557.
void play(int start, int stop, int speed);

// ─── Sound effect helpers (ports of KINGDOM1.INC procedures) ────────────────
// Each plays a characteristic sound that matches the original PC speaker feel.
void foot_step();   // Player movement
void grab_sound();  // Picking up an item
void block_sound(); // Hitting a wall
void none_sound();  // "You have none" (no items)
void static_sound();// Electric/random noise

// ─── Async sound ─────────────────────────────────────────────────────────────
// Plays a timed sequence of (freq, dur_ms) steps on a background thread,
// so the main thread is never blocked.  Each {freq, dur_ms} pair sets the
// speaker to freq (0 = silent) and holds it for dur_ms milliseconds.
// A new call preempts any currently-playing async sequence.
struct SoundCmd { int freq; int dur_ms; };
void sound_async(std::initializer_list<SoundCmd> cmds);
