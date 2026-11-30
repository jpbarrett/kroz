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



// audio.cpp — PC speaker emulation via SDL2 square-wave synthesis
//
// Design: a lock-free frequency variable updated by the main thread; the SDL
// audio callback reads it to generate square-wave samples on the audio thread.
// SDL_LockAudioDevice / SDL_UnlockAudioDevice guard the shared state.

#include "audio.hpp"
#include "input.hpp"   // for input_pump() inside delay_ms
#include <SDL2/SDL.h>
#include <cstring>
#include <cstdio>
#include <cstdlib>     // rand()
#include <vector>
#include <queue>
#ifndef __EMSCRIPTEN__
#include <thread>
#include <mutex>
#include <condition_variable>
#endif

// ─── Module state ─────────────────────────────────────────────────────────────
static SDL_AudioDeviceID s_dev   = 0;
static bool              s_ok    = false;

// ─── Async sounds ─────────────────────────────────────────────────────────────
// FIFO queue: every sound_async() call is enqueued and played in order,
// reproducing the original sequential ding-ding-ding of multiple deaths
// without blocking the main thread.
//   Desktop: a worker thread plays each sequence with sound()/SDL_Delay().
//   Web (Emscripten, no threads on a static host): the audio callback plays
//   the queued sequences itself, timing each step in samples.
#ifndef __EMSCRIPTEN__
static std::thread                          s_sound_thread;
static std::mutex                           s_sq_mutex;
static std::condition_variable              s_sq_cv;
static std::queue<std::vector<SoundCmd>>    s_sound_queue;
static bool                                 s_sq_stop = false;

static void sound_thread_func() {
    while (true) {
        std::vector<SoundCmd> seq;
        {
            std::unique_lock<std::mutex> lk(s_sq_mutex);
            s_sq_cv.wait(lk, []{ return !s_sound_queue.empty() || s_sq_stop; });
            if (s_sq_stop) break;
            seq = std::move(s_sound_queue.front());
            s_sound_queue.pop();
        }

        for (const auto& cmd : seq) {
            sound(cmd.freq);
            if (cmd.dur_ms > 0) SDL_Delay(cmd.dur_ms);
        }
        nosound();
    }
    nosound();
}
#endif

static constexpr int SAMPLE_RATE = 44100;
static constexpr int AMPLITUDE   = 10000; // out of 32767

// Audio-thread state (only modified under device lock)
static volatile int s_freq        = 0;   // 0 = silence
static volatile int s_sample_pos  = 0;   // phase counter

// Square wave at `freq` (0 = silence) into out[0..count).
static void fill_square(int16_t* out, int count, int freq) {
    if (freq <= 0) {
        memset(out, 0, (size_t)count * sizeof(int16_t));
        s_sample_pos = 0;
        return;
    }
    // samples per half-period: determines how many samples at +amp then -amp
    int half = SAMPLE_RATE / (2 * freq);
    if (half < 1) half = 1;

    for (int i = 0; i < count; i++) {
        out[i] = (int16_t)(((s_sample_pos / half) & 1) ? AMPLITUDE : -AMPLITUDE);
        s_sample_pos++;
        if (s_sample_pos >= half * 2) s_sample_pos = 0; // keep pos bounded
    }
}

#ifdef __EMSCRIPTEN__
// Sequence being played by the callback (web only).
static std::queue<std::vector<SoundCmd>> s_sound_queue;
static std::vector<SoundCmd>             s_seq;
static size_t                            s_seq_step = 0;
static int                               s_seq_left = 0;   // samples left in step

static bool next_step() {
    while (true) {
        if (s_seq_step < s_seq.size()) {
            const SoundCmd& c = s_seq[s_seq_step];
            s_seq_left = c.dur_ms > 0 ? c.dur_ms * SAMPLE_RATE / 1000 : 0;
            if (s_seq_left > 0) return true;
            s_seq_step++;                      // zero-length step: skip
            continue;
        }
        if (s_sound_queue.empty()) { s_seq.clear(); return false; }
        s_seq = std::move(s_sound_queue.front());
        s_sound_queue.pop();
        s_seq_step = 0;
    }
}
#endif

// ─── Audio callback ─────────────────────────────────────────────────────────
static void audio_callback(void* /*userdata*/, Uint8* stream, int len) {
    int16_t* out   = reinterpret_cast<int16_t*>(stream);
    int      count = len / sizeof(int16_t);
#ifdef __EMSCRIPTEN__
    // Queued sequences take priority over the current sound() tone.
    while (count > 0 && (s_seq_left > 0 || next_step())) {
        int n = count < s_seq_left ? count : s_seq_left;
        fill_square(out, n, s_seq[s_seq_step].freq);
        out += n; count -= n; s_seq_left -= n;
        if (s_seq_left == 0) s_seq_step++;
    }
    if (count == 0) return;
#endif
    fill_square(out, count, s_freq);
}

// ─── Lifecycle ───────────────────────────────────────────────────────────────
bool audio_init() {
    SDL_AudioSpec want{}, got{};
    want.freq     = SAMPLE_RATE;
    want.format   = AUDIO_S16SYS;
    want.channels = 1;
    want.samples  = 512;
    want.callback = audio_callback;

    s_dev = SDL_OpenAudioDevice(nullptr, 0, &want, &got, 0);
    if (s_dev == 0) {
        fprintf(stderr, "SDL_OpenAudioDevice: %s (audio disabled)\n", SDL_GetError());
        s_ok = false;
        return false;
    }

    SDL_PauseAudioDevice(s_dev, 0); // start playing
    s_ok = true;

#ifndef __EMSCRIPTEN__
    s_sq_stop = false;
    s_sound_thread = std::thread(sound_thread_func);
#endif
    return true;
}

void audio_shutdown() {
#ifndef __EMSCRIPTEN__
    {
        std::lock_guard<std::mutex> lk(s_sq_mutex);
        s_sq_stop = true;
    }
    s_sq_cv.notify_one();
    if (s_sound_thread.joinable()) s_sound_thread.join();
#endif

    if (s_dev) {
        SDL_CloseAudioDevice(s_dev);
        s_dev = 0;
    }
    s_ok = false;
}

// ─── Core primitives ─────────────────────────────────────────────────────────
void sound(int freq) {
    if (!s_ok) return;
    SDL_LockAudioDevice(s_dev);
    s_freq = (freq > 0) ? freq : 0;
    SDL_UnlockAudioDevice(s_dev);
}

void nosound() {
    if (!s_ok) return;
    SDL_LockAudioDevice(s_dev);
    s_freq = 0;
    SDL_UnlockAudioDevice(s_dev);
}

// Delay for `ms` milliseconds, pumping input events so the window stays
// responsive. For very short delays (<= 5ms) we skip the pump overhead.
void delay_ms(int ms) {
    if (ms <= 0) return;
    if (ms <= 5) {
        SDL_Delay(ms);
        return;
    }
    // Pump in chunks so input stays snappy
    Uint32 end = SDL_GetTicks() + (Uint32)ms;
    while (SDL_GetTicks() < end) {
        input_pump();
        Uint32 remaining = end - SDL_GetTicks();
        SDL_Delay(remaining > 8 ? 8 : remaining);
    }
}

// ─── Play (port of KINGDOM1.INC Play procedure) ──────────────────────────────
// Sweeps from start→stop, pausing `speed` ms per step.
void play(int start, int stop, int speed) {
    if (start <= stop) {
        for (int f = start; f <= stop; f++) { sound(f); delay_ms(speed); }
    } else {
        for (int f = start; f >= stop; f--) { sound(f); delay_ms(speed); }
    }
    nosound();
}

// ─── Sound effect helpers ─────────────────────────────────────────────────────
// Each is a faithful time-domain port of the Pascal busy-loop sounds,
// converted from iteration-count-based to fixed-duration timing.
// The "feel" (pitch contour and duration) matches the original.

// FootStep — two-part stepping sound (KINGDOM1.INC FootStep)
// Original (FastPC): 50 rapid sound() calls at 350-899Hz, nosound, delay(120),
// then 60 rapid sound() calls at 150-199Hz, nosound.
// The loops are sub-millisecond on DOS — just brief clicks/pops.
// The 120ms silence between them defines the footstep rhythm.
void foot_step() {
    sound(200); SDL_Delay(15);   // must exceed one audio buffer (~11.6ms)
    nosound();
    delay_ms(70);
    sound(150); SDL_Delay(15);
    nosound();
}

// GrabSound — ascending random noise burst for pickup (KINGDOM1.INC GrabSound)
void grab_sound() {
    Uint32 t = SDL_GetTicks() + 35;
    while (SDL_GetTicks() < t) { sound(rand() % 1000 + 1000); }
    nosound();
}

// BlockSound — descending low tones for wall collision (KINGDOM1.INC BlockSound)
void block_sound() {
    for (int f = 60; f >= 30; f--) {
        sound(f);
        delay_ms(2);
    }
    nosound();
}

// NoneSound — "you have none" double-beep pattern (KINGDOM1.INC NoneSound)
void none_sound() {
    for (int i = 0; i < 5; i++) {
        sound(400); delay_ms(10);
        nosound();  delay_ms(10);
        sound(700); delay_ms(10);
        nosound();  delay_ms(10);
    }
}

// StaticSound — electric crackling noise (KINGDOM1.INC Static)
// Original flashes the border color and plays random high-freq bursts.
void sound_async(std::initializer_list<SoundCmd> cmds) {
    if (!s_ok) return;
#ifdef __EMSCRIPTEN__
    SDL_LockAudioDevice(s_dev);
    s_sound_queue.emplace(cmds);
    SDL_UnlockAudioDevice(s_dev);
#else
    {
        std::lock_guard<std::mutex> lk(s_sq_mutex);
        s_sound_queue.emplace(cmds);
    }
    s_sq_cv.notify_one();
#endif
}

void static_sound() {
    for (int i = 0; i < 33; i++) {
        if (rand() % 2 == 0) {
            int dur = rand() % 60 + 10; // ms equivalent of random(60)+10 iterations
            Uint32 t = SDL_GetTicks() + (Uint32)(dur / 4 + 1);
            while (SDL_GetTicks() < t) { sound(rand() % 4000 + 3000); }
        } else {
            nosound();
            delay_ms(rand() % 30);
        }
    }
    nosound();
}
