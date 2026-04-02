// main.cpp — Kingdom of Kroz II SDL2 port entry point (Phase 1)
// Initializes SDL2, creates window/renderer, renders a test pattern
// of the CP437 character set to verify the font atlas is correct.
#include <SDL2/SDL.h>
#include <cstdio>
#include <cstring>
#include "renderer.hpp"
#include "types.hpp"
#include "audio.hpp"
#include "input.hpp"

// Tile showcase entry
struct TileDemo { uint8_t ch; uint8_t fg; const char* name; };

static const TileDemo TILE_DEMOS[] = {
    {CH_PLAYER,    14, "Player"},
    {CH_GEM,        9, "Gem"},
    {CH_WALL,       7, "Wall"},
    {CH_STAIRS,    15, "Stairs"},
    {CH_BLOCK,      6, "Block"},
    {142,          12, "Slow"},   // CP437 #142 = Slow monster display char
    {234,           9, "Fast"},   // CP437 #234 = Fast monster display char (Omega)
    {CH_ROPE,       7, "Rope"},
    {CH_LAVA,       4, "Lava"},
    {CH_NUGGET,    14, "Nugget"},
    {CH_AMULET,    13, "Amulet"},
    {CH_TABLET,    15, "Tablet"},
    {CH_ROCK,       6, "Rock"},
    {CH_EWALL,     11, "EWall"},
};
static constexpr int TILE_DEMO_COUNT = (int)(sizeof(TILE_DEMOS)/sizeof(TILE_DEMOS[0]));

static void render_test_screen() {
    renderer_clear();

    // ── Row 1: Title bar ──────────────────────────────────────────────────────
    draw_fill_rect(1, 1, COLS, 1, 1); // blue title bar
    draw_string(1, 1, "  KINGDOM OF KROZ II  -  SDL2 Port  -  Phase 1: Font Test  ", 15, 1);

    // ── Rows 2-18: CP437 character grid (all 256 chars, 16 per row) ───────────
    for (int row = 0; row < 16; row++) {
        char label[8];
        snprintf(label, sizeof(label), " %02X:", row * 16);
        draw_string(1, row + 2, label, 14, 0);
        for (int col = 0; col < 16; col++) {
            uint8_t ch = (uint8_t)(row * 16 + col);
            draw_cell(5 + col * 2, row + 2, ch, 15, 0);
            draw_cell(6 + col * 2, row + 2, ' ', 7, 0);
        }
        draw_string(38, row + 2, label + 1, 8, 0);
    }

    // ── Row 20: Key game tile showcase ───────────────────────────────────────
    draw_string(1, 20, "Key tiles:", 7, 0);
    int tx = 12;
    for (int i = 0; i < TILE_DEMO_COUNT && tx <= 75; i++) {
        draw_cell(tx, 20, TILE_DEMOS[i].ch, TILE_DEMOS[i].fg, 0);
        draw_string(tx + 1, 20, TILE_DEMOS[i].name, 8, 0);
        tx += (int)strlen(TILE_DEMOS[i].name) + 2;
    }

    // ── Row 21: CGA palette swatch ───────────────────────────────────────────
    draw_string(1, 21, "CGA palette:", 7, 0);
    for (int c = 0; c < 16; c++) {
        draw_cell(14 + c * 2, 21, CH_BLOCK, c, 0);
        draw_cell(15 + c * 2, 21, ' ', 0, 0);
    }

    // ── Row 22: Box-drawing demo ─────────────────────────────────────────────
    draw_string(1, 22, "Box chars:", 7, 0);
    // Draw a small double-line box: ╔═══╗ etc.
    draw_cell(12, 22, 201, 15, 0); // ╔
    for (int c = 13; c <= 18; c++) draw_cell(c, 22, 205, 15, 0); // ═
    draw_cell(19, 22, 187, 15, 0); // ╗
    // Block fill sample
    for (int c = 21; c <= 27; c++) draw_cell(c, 22, CH_BLOCK, 10, 2);
    draw_string(29, 22, "Block fill", 10, 2);

    // ── Row 24: Status bar ───────────────────────────────────────────────────
    draw_fill_rect(1, 24, COLS, 24, 0);
    draw_string(2, 24, "Press ESC to quit", 8, 0);

    // ── Row 25: Bottom border ─────────────────────────────────────────────────
    draw_fill_rect(1, 25, COLS, 25, 1);
    draw_string(2, 25, "Kingdom of Kroz II (c) 1987 Apogee Software | SDL2 port (c) GPL2", 14, 1);

    renderer_present();
}

int main(int /*argc*/, char* /*argv*/[]) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Kingdom of Kroz II",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WIN_W, WIN_H,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        // Fallback to software renderer
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer) {
        fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Scale renderer to always fill the window correctly when resized
    SDL_RenderSetLogicalSize(renderer, WIN_W, WIN_H);

    if (!renderer_init(window, renderer)) {
        fprintf(stderr, "renderer_init failed\n");
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    audio_init(); // failure is non-fatal; game runs silently

    render_test_screen();

    // ── Status line showing last key received ────────────────────────────────
    auto show_key_status = [&](uint8_t k) {
        draw_fill_rect(1, 23, COLS, 23, 0);
        char buf[64];
        snprintf(buf, sizeof(buf), " Last key: %d  (ESC/Q=quit)", (int)k);
        draw_string(1, 23, buf, 11, 0);
        renderer_present();
    };
    show_key_status(0);

    bool running = true;
    while (running) {
        uint8_t k = get_key(); // pumps SDL events internally
        if (k == KEY_QUIT) {
            running = false;
        } else if (k != KEY_NONE) {
            show_key_status(k);
            // Play a tone matching the keycode so audio is audible
            sound(200 + k * 8);
            delay_ms(80);
            nosound();
            render_test_screen();
            show_key_status(k);
        }

        // Redraw on window expose (handled via input_pump above, but
        // we also need to handle the SDL_WINDOWEVENT here)
        {
            // drain any remaining non-key events the input pump left
            SDL_Event ev;
            while (SDL_PollEvent(&ev)) {
                if (ev.type == SDL_QUIT) running = false;
                if (ev.type == SDL_WINDOWEVENT &&
                    ev.window.event == SDL_WINDOWEVENT_EXPOSED) {
                    render_test_screen();
                    show_key_status(k);
                }
            }
        }
        SDL_Delay(16);
    }

    renderer_shutdown();
    audio_shutdown();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
