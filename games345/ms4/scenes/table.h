// SPDX-License-Identifier: GPL-3.0-only
// Metal Slug 4's table (margin/game.h says what each value is). Found in its own program and work RAM; the engine is
// Metal Slug 3's, moved: the routine that writes a map's columns to VRAM is at 0B372A (Metal Slug 3's at 0179EA).
#pragma once
#include "../margin/game.h"

namespace ms4 {
// A plain cartridge: the word written to 2FFFF0 is the megabyte seen at 200000, after the first
inline uint32_t bank(uint16_t select) { return ((select & 7) + 1) * 0x100000u; }

inline constexpr margin::Game table = {
    .minProgram = 0x500000,
    .nodesFrom = 0x400,
    .nodesTo = 0x100000,
    .bankTable = 0x02CE,
    .banks = 80,
    .bank = bank,
    .nodeKind = 4,
    .right = {0x0C, 0x200},
    .down = {0x14, 0x800},
    .levelBottom = 0x400,
    .follow = 0x10,
    .blackTile = 0xffff, // none seen yet
    .scroll = {0xAA54, 0xCAD4, 0xEB54},
    .at = {.x = 0x14, .y = 0x18, .first = 0x26, .map = 0x2E, .column = 0x32, .row = 0x34},
    .ring = {1, 33, 285},
    .farRings = {65, 73, 97, 105, 317},
    .repeatRings = {285, 33, 1},
    .stillRings = {1, 33, 285, 317, 329},
    .front = 65,
    .firstObject = 33,
    .propPalette = -1,
    .submitOp = {0x64dc, 0x64de},
    .submit = {{0x9c41e, false, false}, {0x9c6e8, false, false}, {0x9c9ba, true, false}, {0x9cc92, true, false},
        {0x9f61a, false, true}, {0x9f8e0, false, true}, {0x9fbae, true, true}, {0x9fe82, true, true}},
    .limits = {.table = 0x5f12,
        .rects = 7,
        .left = 28,
        .width = 264,
        .ground = 0x80,
        .water = 0x400}, // Metal Slug 3's, the lookup at 0B1D96
    .kept = {.at = 0xFD84,
        .lives = 4,
        .unused = 5,
        .cont = 6,
        .level = 7,
        .time = 8,
        .show = 11}, // table at 1536: the same places as in Metal Slug 3
    .box = {.face = {0x4099be, 0x409b96}, .tile = 0xba41, .ends = true},
    .fade = {0x4e0, 0x4e7},
    .mirrorSides = 14,
    .soil = {.line = 130, .left = 20, .right = 12}, // Metal Slug 3's; used only where Scene::found sets f.page
    .soldier = {.after = 381, .before = 0, .palFrom = 1, .palTo = 0, .top = 0, .maxWorld = 0}, // none
};
} // namespace ms4
