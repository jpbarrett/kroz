// levels.hpp — level data setup and dispatch
#pragma once

// Populate DF[] with object-count strings for procedural levels.
// Port of KINGDOM1.INC Define_Levels.
void define_levels();

// Dispatch: call the appropriate LevelN() function for the current Level,
// or create_playfield() for procedural levels.
// Port of KINGDOM5.INC Next_Level.
void next_level();

// Individual hand-authored level setup functions.
// Each copies FP data, calls convert_format(), then sets level-specific flags.
void level1();  void level2();  void level4();  void level6();
void level8();  void level10(); void level12(); void level14();
void level16(); void level18(); void level20(); void level22();
void level24(); void level25();
