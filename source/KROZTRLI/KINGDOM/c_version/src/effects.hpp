// effects.hpp — scoring, death, special tile effects, level transition
#pragma once

// Port of KINGDOM1.INC AddScore.
void add_score(int what);

// Port of KINGDOM1.INC Dead. dead_dot = flash player before dying.
void dead(bool dead_dot);

// Port of KINGDOM4.INC Tome_Effects / Tome_Message.
void tome_effects();
void tome_message();

// Port of KINGDOM5.INC Tablet_Message.
void tablet_message(int level);

// Port of KINGDOM1.INC End_Routine (Level 25 completion).
void end_routine();

// Level transition animation: clear playfield, load next level, display it.
// Called after going down stairs. Level global must already be updated.
void level_transition();

// Exit the game (port of KINGDOM1.INC Sign_Off).
void sign_off();
