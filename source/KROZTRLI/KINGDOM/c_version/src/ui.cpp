// ui.cpp — HUD, text, border (ports of KINGDOM1.INC / KINGDOM4.INC)
#include "ui.hpp"
#include "globals.hpp"
#include "renderer.hpp"
#include "input.hpp"
#include "audio.hpp"
#include "types.hpp"
#include <cstdio>
#include <cstring>

// ─── Text output ─────────────────────────────────────────────────────────────
void ui_print(int x, int y, const char* msg, uint8_t fg, uint8_t bg) {
    draw_string(x, y, msg, fg, bg);
}

// Print a number right-justified in the HUD column (col 69-77), row y.
// Mirrors Pascal PrintNum: clears cols 70-76, then writes the number centred.
// If y==2 (Score row) and Score>0, appends a '0' (score is stored /10).
// If y==11 (Whips row) and WhipPower > 2, appends '+N' suffix.
void ui_print_num(int y, int32_t num) {
    // Clear the number area
    draw_string(70, y, "       ", 4, 7);

    char buf[32];
    if (y == 2 && Score > 0) {
        snprintf(buf, sizeof(buf), "%d0", (int)num);
    } else if (y == 11 && WhipPower > 2) {
        snprintf(buf, sizeof(buf), "%d+%d", (int)num, WhipPower - 2);
    } else {
        snprintf(buf, sizeof(buf), "%d", (int)num);
    }

    // Centre within columns 70-76 (7 chars wide), matching Pascal logic:
    //   gotoxy(73 - length(StrVal) div 2, ypos)
    int len = (int)strlen(buf);
    int col = 73 - len / 2;
    draw_string(col, y, buf, 4, 7);
}

// ─── Flash message ───────────────────────────────────────────────────────────
// Cycles foreground colour 13→15→13… on row y, column x, until key pressed.
void flash(int x, int y, const char* msg) {
    clear_keys();
    uint8_t counter = 13;
    while (!keypressed()) {
        counter = (counter >= 15) ? 13 : counter + 1;
        draw_string(x, y, msg, counter, 0);
        renderer_present();
        SDL_Delay(20);
    }
    restore_border();
}

// ─── Border ──────────────────────────────────────────────────────────────────
// Draws the 4-sided playfield border (cols 1-66, rows 1-25) in random colours.
// Matches Pascal Border in KINGDOM1.INC lines 339-360.
void border() {
    BC = (rand() % 8) + 8;   // bright colour (8-15)
    BB = (rand() % 7) + 1;   // background (1-7)

    // Top and bottom rows
    for (int i = 1; i <= 66; i++) {
        draw_cell(i, 1,  CH_BLOCK, BC, BB);
        draw_cell(i, 25, CH_BLOCK, BC, BB);
    }
    // Left and right columns
    for (int i = 2; i <= 24; i++) {
        draw_cell(1,  i, CH_BLOCK, BC, BB);
        draw_cell(66, i, CH_BLOCK, BC, BB);
    }
}

// Redraws just the bottom border row (used after flash messages).
// Matches Pascal Restore_Border lines 362-368.
void restore_border() {
    for (int x = 2; x <= 65; x++)
        draw_cell(x, 25, (uint8_t)178, BC, BB);  // 178 = ▓ = CH_BLOCK
}

// ─── HUD ─────────────────────────────────────────────────────────────────────
// Draws the static label text in the right panel (cols 67-80, rows 1-25).
// Matches the col/print calls at end of Init_Screen (KINGDOM4.INC lines 159-174).
void draw_hud_labels() {
    // Fill right panel background (cols 67-80)
    draw_fill_rect(67, 1, 80, 25, 1);   // CGA blue background

    // Yellow label text
    ui_print(71,  1, "Score",     14, 1);
    ui_print(71,  4, "Level",     14, 1);
    ui_print(71,  7, "Gems",      14, 1);
    ui_print(71, 10, "Whips",     14, 1);
    ui_print(69, 13, "Teleports", 14, 1);
    ui_print(71, 16, "Keys",      14, 1);

    // OPTIONS header
    draw_fill_rect(70, 19, 79, 19, 4);   // red background
    ui_print(70, 19, "OPTIONS", 11, 4);

    // Command hints — bright initial letter, then normal text
    auto hint = [&](int row, char letter, const char* rest) {
        char lb[2] = {letter, '\0'};
        draw_cell(70, row, (uint8_t)letter, 15, 1);
        draw_string(71, row, rest, 7, 1);
    };
    hint(20, 'W', "hip");
    hint(21, 'T', "eleport");
    hint(22, 'P', "ause");
    hint(23, 'Q', "uit");
    hint(24, 'S', "ave");
    hint(25, 'R', "estore");
}

// Refresh all live HUD numbers.
// Matches Pascal Update_Info (KINGDOM1.INC lines 326-337).
void update_info() {
    // HUD background is blue (1), number text is red on blue (fg=4 bg=7 in Pascal
    // means textcolor(4), textbackground(7) = red on white — but in the right panel
    // the background was set to blue(1).  We match the Pascal visual: numbers use
    // col(4,7) bak(7,0) which renders as dark-red on white in original.  In our
    // port we keep the same pair so it stands out from the blue labels.
    g_fg = 4; g_bg = 7;

    ui_print_num(2,  Score);
    ui_print_num(5,  Level);

    // Gems: low count (≤9) shown in bright red/yellow to warn player
    if (Gems > 9) {
        g_fg = 4; g_bg = 7;
        ui_print_num(8, Gems);
    } else {
        g_fg = 20 & 15;  // Pascal col(20,23) in color mode = col(20): high nibble stripped
        // In original DOS: textattr = (bg<<4)|fg; col(20) = textcolor(20) → 20&0xF = 4 (red)
        // We'll just use bright red (12) on white (7) for the warning
        draw_string(70, 8, "       ", 12, 7);
        char buf[16]; snprintf(buf, sizeof(buf), "%d", Gems);
        int col = 73 - (int)strlen(buf) / 2;
        draw_string(col, 8, buf, 12, 7);
    }

    ui_print_num(11, Whips);
    ui_print_num(14, Teleports);
    ui_print_num(17, Keys);

    g_fg = 7; g_bg = 0;
}

// ─── Init_Screen ─────────────────────────────────────────────────────────────
// Resets all game state and draws the initial HUD.
// Port of KINGDOM4.INC Init_Screen (lines 88-175), minus the Title() call.
void init_screen() {
    Slow_ch    = (char)142;   // Ä in CP437
    Medium_ch  = (char)153;   // Ö in CP437
    Fast_ch    = (char)234;   // Ω in CP437
    Restart    = false;
    Score      = 0;
    Level      = 1;
    Whips      = 0;
    Teleports  = 1000000;
    Keys       = 1000000; //INVINCIBLE MODE
    WhipPower  = 2;

    switch (Difficulty) {
        case 9: Gems=250; Whips=100; Teleports=50; Keys=1; WhipPower=3; break;
        case 8: Gems=20;  Whips=10;  break;
        case 5: Gems=15;  break;
        case 2: Gems=10;  break;
        default: Gems=20; Whips=10; break;
    }

    Whips      = 100000000; //INVINCIBLE MODE!!!

    FloorPattern  = false;
    Replacement   = 0;
    Bonus         = 0;
    LavaFlow      = false;
    LavaRate      = 0;
    EvapoRate     = 0;
    MagicEWalls   = false;
    GravOn        = false;
    GravRate      = 20;
    GravCounter   = 0;
    TreeRate      = -1;
    HideRock      = false;
    HideStairs    = false;
    HideLevel     = false;
    HideCreate    = false;
    HideOpenWall  = false;
    HideTrap      = false;
    HideGems      = false;
    HideMBlock    = false;

    g_FoundSet.reset();
    if (Difficulty == 2 || Difficulty == 9)
        g_FoundSet.set(); // set all bits

    GenNum     = 0;
    Sideways   = false;
    OneMove    = false;
    GenFactor  = 28;  // always use FastPC value in SDL port

    if (MixUp) {
        Gems       = 60;
        Whips      = 30;
        Teleports  = 15;
        Keys       = 2;
        g_FoundSet.set();
    }

    PX = rand() % X_SIZE + X_BOT;
    PY = rand() % Y_SIZE + Y_BOT;

    // Timer speeds (using FastPC values throughout since we have real timing)
    BTime = 9;  STime = 10;  MTime = 8;  FTime = 6;
    SkipTime = 0;

    for (int i = 1; i <= T_MAX; i++) T[i] = -1;
    T[1] = 5;  T[2] = 6;  T[3] = 7;  T[8] = 6;

    // Draw right panel
    draw_hud_labels();
    update_info();
}
