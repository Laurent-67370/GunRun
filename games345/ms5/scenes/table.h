// SPDX-License-Identifier: GPL-3.0-only
// Metal Slug 5's table (margin/game.h says what each value is; the evidence is in ms5-study/NOTES.md). Values marked
// (?) are Metal Slug 3's, not seen in Metal Slug 5.
#pragma once
#include "../margin/game.h"

namespace ms5 {
// NEO-PVC: 2FFFF2 = 2000, 2FFFF0 = 0 puts the program's 300000 at 200000 (offset = 100000 + (2FFFF2 << 8 | 2FFFF0 >>
// 8)); every map is there
inline uint32_t bank(uint16_t) { return 0x300000; }

inline constexpr margin::Game table = {
    .minProgram = 0x500000,
    .nodesFrom = 0x400,
    .nodesTo = 0x100000,
    .bankTable = 0,
    .banks = 77,
    .bank = bank,         // banks: here the count of maps, numbers 0 to 76
    .mapTable = 0x300004, // long there: the maps' pointers (each to {w, h}, then the cells)
    .size = 4,            // width in the descriptor (Metal Slug 3 and 4: 8), height next to it
    .mapRows = 136,       // map 8 has 135
    .leastColumn = -128,  // Mission 4's sky starts at -40
    .nodeKind = 4,
    .right = {-1, 0},
    .down = {-1, 0},
    .levelBottom = 0x400,
    .follow = -1,        // The links' form is there, none is used
    .blackTile = 0xffff, // none seen; 0100 is the empty tile
    .scroll = {0x9156, 0xB1D6, 0xD256},
    .at = {.x = 0x14, .y = 0x18, .first = 0x26, .map = 0x2E, .column = 0x32, .row = 0x34},
    .ring = {1, 33, 285},
    .farRings = {97, 253, 65, 73, 317}, // 97 and 253 seen (B1D6's); the others (?)
    .repeatRings = {285, 33, 1},
    .stillRings = {1, 33, 285, 317, 329}, // ?
    .front = 65,                          // (?) rings 97, 253, 285 are above it; see NOTES 4
    .firstObject = 33,
    .propPalette = -1,
    .rowAttr = true,              // A row is {attribute, tile}, not {tile}
    .submitOp = {0x64da, 0x64dc}, // Up, down
    .submit = {{0xf2fe, false, false}, {0xf6f0, false, false}, {0xfaea, true, false}, {0xfeea, true, false},
        {0x13c1a, false, true}, {0x14008, false, true}, {0x143fe, true, true}, {0x147fa, true, true}},
    // eight at 04BCA0, {28, top, 264, height}; the one more at 03DEF2 is the walking pod's in the subway
    .limits = {.table = 0x4bca0, .rects = 8, .left = 28, .width = 264, .ground = 0x80, .more = 0x3def2},
    .kept = {.at = 0xFD84,
        .lives = 4,
        .unused = 5,
        .cont = 6,
        .level = 7,
        .time = 8,
        .show = 11},                               // table at 2AC8: the same places as in Metal Slug 3
    .box = {.face = {0x229d, 0x2382}, .loose = 1}, // The first tile of each side of the box
    .fade = {0x4e0, 0x4e7},
    .mirrorSides = 14,                                                                         // ?
    .soil = {.line = 130, .left = 20, .right = 12},                                            // (?) Game Over not seen
    .soldier = {.after = 381, .before = 0, .palFrom = 1, .palTo = 0, .top = 0, .maxWorld = 0}, // none
};
} // namespace ms5
