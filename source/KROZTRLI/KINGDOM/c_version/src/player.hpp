// player.hpp — player movement and interaction (ports of KINGDOM1.INC / KINGDOM4.INC / KINGDOM5.INC)
#pragma once
#include <cstdint>

// Move player one step (XWay, YWay). human=true for player-initiated move.
// Port of KINGDOM1.INC Go.
void go(int xway, int yway, bool human);

// Push a rock two cells in direction (XWay, YWay). Port of KINGDOM1.INC MoveRock.
void move_rock(int xway, int yway);

// Apply whip-hit effect to tile at (x, y) with display char ch.
// Port of KINGDOM4.INC Hit.
void hit(int x, int y, uint8_t ch);

// Fire a spear rightward / leftward from the player.
// Port of KINGDOM4.INC Shoot_Right / Shoot_Left.
void shoot_right(int xway, int yway, bool human);
void shoot_left(int xway, int yway, bool human);

// Handle player interaction with the tile at (PX+xway, PY+yway).
// Port of KINGDOM5.INC Move.
void game_move(int xway, int yway, bool human);

// Process one player input event (key dispatch).
// Port of KINGDOM.PAS Player_Move.
void player_move();
