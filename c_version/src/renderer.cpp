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




// renderer.cpp — SDL2 text-mode renderer implementation
#include "renderer.hpp"
#include "font_data.hpp"
#include <cstring>
#include <cstdio>

// ─── CGA palette ─────────────────────────────────────────────────────────────
const SDL_Color CGA_PALETTE[16] = {
    {  0,   0,   0, 255}, // 0  Black
    {  0,   0, 170, 255}, // 1  Blue
    {  0, 170,   0, 255}, // 2  Green
    {  0, 170, 170, 255}, // 3  Cyan
    {170,   0,   0, 255}, // 4  Red
    {170,   0, 170, 255}, // 5  Magenta
    {170,  85,   0, 255}, // 6  Brown
    {170, 170, 170, 255}, // 7  Light Gray
    { 85,  85,  85, 255}, // 8  Dark Gray
    { 85,  85, 255, 255}, // 9  Light Blue
    { 85, 255,  85, 255}, // 10 Light Green
    { 85, 255, 255, 255}, // 11 Light Cyan
    {255,  85,  85, 255}, // 12 Light Red
    {255,  85, 255, 255}, // 13 Light Magenta
    {255, 255,  85, 255}, // 14 Yellow
    {255, 255, 255, 255}, // 15 White
};

// ─── Module state ─────────────────────────────────────────────────────────────
static SDL_Renderer* s_renderer  = nullptr;
static SDL_Texture*  s_font_tex  = nullptr;
static SDL_Texture*  s_screen_tex = nullptr;  // persistent off-screen framebuffer

uint8_t g_fg = 7;  // default: light gray
uint8_t g_bg = 0;  // default: black

// ─── Font texture creation ───────────────────────────────────────────────────
// The font texture is a 128x256 RGBA surface: 16 columns x 16 rows of 8x16 glyphs.
// Glyph pixels are white (255,255,255,255) where the bit is 1, transparent (0) otherwise.
// We modulate the color when blitting via SDL_SetTextureColorMod.
static SDL_Texture* create_font_texture(SDL_Renderer* rend) {
    const int TEX_W = 16 * GLYPH_W;   // 128
    const int TEX_H = 16 * GLYPH_H;   // 256

    SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormat(0, TEX_W, TEX_H, 32,
                                                        SDL_PIXELFORMAT_RGBA8888);
    if (!surf) {
        fprintf(stderr, "SDL_CreateRGBSurfaceWithFormat: %s\n", SDL_GetError());
        return nullptr;
    }
    SDL_FillRect(surf, nullptr, SDL_MapRGBA(surf->format, 0, 0, 0, 0));

    uint32_t* pixels = static_cast<uint32_t*>(surf->pixels);
    const int pitch  = surf->pitch / sizeof(uint32_t);

    for (int glyph = 0; glyph < 256; glyph++) {
        int gx = (glyph % 16) * GLYPH_W;
        int gy = (glyph / 16) * GLYPH_H;
        for (int row = 0; row < 16; row++) {
            uint8_t bits = FONT_8X16[glyph][row];
            for (int col = 0; col < 8; col++) {
                if (bits & (0x80 >> col)) {
                    int px = gx + col;
                    int py = gy + row;
                    pixels[py * pitch + px] =
                        SDL_MapRGBA(surf->format, 255, 255, 255, 255);
                }
            }
        }
    }

    SDL_Texture* tex = SDL_CreateTextureFromSurface(rend, surf);
    SDL_FreeSurface(surf);
    if (!tex) {
        fprintf(stderr, "SDL_CreateTextureFromSurface: %s\n", SDL_GetError());
        return nullptr;
    }
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    return tex;
}

// ─── Public API ──────────────────────────────────────────────────────────────
static SDL_Window* s_window = nullptr;

void renderer_set_title(const char* title) {
    if (s_window) SDL_SetWindowTitle(s_window, title);
}

bool renderer_init(SDL_Window* window, SDL_Renderer* renderer) {
    s_window = window;
    s_renderer = renderer;
    s_font_tex = create_font_texture(renderer);
    if (!s_font_tex) return false;

    // Create a persistent off-screen framebuffer.  All draw calls target this
    // texture so the image survives the SDL_RenderPresent buffer swap.
    s_screen_tex = SDL_CreateTexture(renderer,
                                     SDL_PIXELFORMAT_RGBA8888,
                                     SDL_TEXTUREACCESS_TARGET,
                                     WIN_W, WIN_H);
    if (!s_screen_tex) {
        fprintf(stderr, "SDL_CreateTexture (screen): %s\n", SDL_GetError());
        return false;
    }

    // Make the off-screen texture the active render target and clear it.
    SDL_SetRenderTarget(s_renderer, s_screen_tex);
    SDL_SetRenderDrawColor(s_renderer, 0, 0, 0, 255);
    SDL_RenderClear(s_renderer);
    return true;
}

void renderer_shutdown() {
    SDL_SetRenderTarget(s_renderer, nullptr);
    if (s_screen_tex) { SDL_DestroyTexture(s_screen_tex); s_screen_tex = nullptr; }
    if (s_font_tex)   { SDL_DestroyTexture(s_font_tex);   s_font_tex   = nullptr; }
    s_renderer = nullptr;
}

void draw_cell(int x, int y, uint8_t ch, uint8_t fg, uint8_t bg) {
    // Convert 1-indexed Pascal coords to 0-indexed pixel coords
    int px = (x - 1) * GLYPH_W * SCALE;
    int py = (y - 1) * GLYPH_H * SCALE;
    int pw = GLYPH_W * SCALE;
    int ph = GLYPH_H * SCALE;

    SDL_Rect dst = {px, py, pw, ph};

    // 1. Fill background
    const SDL_Color& bgc = CGA_PALETTE[bg & 7];
    SDL_SetRenderDrawColor(s_renderer, bgc.r, bgc.g, bgc.b, 255);
    SDL_RenderFillRect(s_renderer, &dst);

    // 2. Blit glyph in foreground color
    if (ch != 0 && ch != ' ') {
        int gx = (ch % 16) * GLYPH_W;
        int gy = (ch / 16) * GLYPH_H;
        SDL_Rect src = {gx, gy, GLYPH_W, GLYPH_H};
        const SDL_Color& fgc = CGA_PALETTE[fg & 15];
        SDL_SetTextureColorMod(s_font_tex, fgc.r, fgc.g, fgc.b);
        SDL_RenderCopy(s_renderer, s_font_tex, &src, &dst);
    }
}

void draw_fill_rect(int x1, int y1, int x2, int y2, uint8_t bg) {
    int px = (x1 - 1) * GLYPH_W * SCALE;
    int py = (y1 - 1) * GLYPH_H * SCALE;
    int pw = (x2 - x1 + 1) * GLYPH_W * SCALE;
    int ph = (y2 - y1 + 1) * GLYPH_H * SCALE;
    SDL_Rect dst = {px, py, pw, ph};
    const SDL_Color& bgc = CGA_PALETTE[bg & 7];
    SDL_SetRenderDrawColor(s_renderer, bgc.r, bgc.g, bgc.b, 255);
    SDL_RenderFillRect(s_renderer, &dst);
}

void draw_string(int x, int y, const char* s, uint8_t fg, uint8_t bg) {
    for (int i = 0; s[i]; i++)
        draw_cell(x + i, y, (uint8_t)s[i], fg, bg);
}

void renderer_present() {
    // Blit the persistent off-screen framebuffer to the actual screen,
    // then swap.  After the swap, set the render target back to the
    // off-screen texture so all subsequent draw_cell calls keep working.
    SDL_SetRenderTarget(s_renderer, nullptr);
    SDL_RenderCopy(s_renderer, s_screen_tex, nullptr, nullptr);
    SDL_RenderPresent(s_renderer);
    SDL_SetRenderTarget(s_renderer, s_screen_tex);
}

void renderer_clear() {
    SDL_SetRenderDrawColor(s_renderer, 0, 0, 0, 255);
    SDL_RenderClear(s_renderer);
}
