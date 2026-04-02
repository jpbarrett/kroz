// playfield.hpp — playfield parsing, creation, and rendering
// Ports of KINGDOM4.INC: Parse_Field, Create_Playfield, Display_Playfield
// and KINGDOM1.INC: Convert_Format
#pragma once

// Convert the current FP[1..23][1..64] byte arrays into PF[x][y] tile IDs.
// Also resets and populates the monster position arrays (SX/SY etc.).
// Port of KINGDOM1.INC Convert_Format.
void convert_format();

// Parse DF[Level] object-count string into Parsed[1..ToTObjects].
// Port of KINGDOM4.INC Parse_Field.
void parse_field();

// Randomly place all objects from Parsed[] onto the playfield.
// Used for procedurally-generated levels (those without hand-authored FP data).
// Port of KINGDOM4.INC Create_Playfield.
void create_playfield();

// Render the entire playfield (PF[2..65][2..24]) to the screen.
// Port of KINGDOM4.INC Display_Playfield.
void display_playfield();
