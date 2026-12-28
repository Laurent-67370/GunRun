// SPDX-License-Identifier: GPL-3.0-only
// What the general margin code has to be told about a game: one table of constants (games/<game>/table.h).
// The engine is the same from Metal Slug 3 on; what changes from game to game is mostly WHERE things are, so a new game
// starts by finding these values. The scene-by-scene exceptions are not here but in the game's hooks (margin/scenes.h).
#pragma once
#include <cstdint>

namespace margin {
// An instruction at which the game has just decided whether to hand a column of an object to the sprite list
// (machine/m68k.cpp, margin/preclip.h)
struct Submit {
    uint32_t at;
    bool flipped; // Its tiles are read from the end
    bool down;    // This routine hands sprites out from the top of the list downwards
};

// A link between two maps: its op word, and the bit of its side word that must be set
struct Side {
    int op, side;
};

struct Game {
    // --- the program ROM ---
    uint32_t minProgram;               // A program smaller than this is not the game's
    uint32_t nodesFrom, nodesTo;       // Where map descriptors and nodes can be (the fixed first megabyte)
    uint32_t bankTable;                // table of map places: (bank register word, pointer long, a word more) each
    unsigned banks;                    // Its entries
    uint32_t (*bank)(uint16_t select); // program offset at which that bank register value puts 200000
    // Metal Slug 5: a descriptor names its map by number, {number, ground, width, height}. The long here points to the
    // table of the maps, each {width, height} and then its cells; banks is their count. 0: the bank table's way
    uint32_t mapTable = 0;
    int size = 8;          // Where in a descriptor the map's width is, its height next to it
    int mapRows = 128;     // rows of the tallest map
    int leastColumn = -32; // A map that starts further left of its scroll's start than this is not believed
    int nodeKind;          // The word a map's node begins with
    Side right, down;      // links to the map on the right and to the one below
    int levelBottom;       // side bit: the two maps' bottom rows are level, not their top ones
    int follow;            // op of an entry that goes on in another list
    int blackTile;         // The solid black tile rooms end in
    // --- work RAM (offsets in its 64 KB) ---
    uint32_t scroll[3]; // The game's three scroll records

    // And what is where in one
    struct {
        uint32_t x, y, first, map, column, row;
    } at;

    // --- which sprites the engine gives to what ---
    // The back layers' rings of 32: far, near, and near in the scenes that use the high one
    int ring[3];
    int farRings[5];    // Where the third layer's ring can be
    int repeatRings[3]; // rings that can hold 16 columns twice over
    // rings that can hold a still picture without a map of its own (the skies of an ending)
    int stillRings[5];
    int front;       // scenery rings from this sprite on are in front of the characters
    int firstObject; // objects' columns are never below this sprite
    // loose objects of this palette may belong to the near layer (Scene::props decides)
    int propPalette;
    // --- the routines that hand objects' columns out, in address order ---
    bool rowAttr = false; // Each row of a column has its own attribute: {attribute, tile}, not {tile}
    int submitOp[2];      // The instruction there: BCC.S, to either of two places
    Submit submit[8];

    // --- how far the player may go (margin/reach.h); rects 0: the cartridge's own limits stay ---
    // {left, top, width, height} each, all alike; the ground's ring in a scroll record
    struct {
        uint32_t table;
        int rects, left, width;
        uint32_t ground;
        uint32_t more = 0;
    } limits;

    // (more: one like them that stands apart, a vehicle's own; 0: none)
    // --- the kept settings as the BIOS hands them over (margin/dips.h); at 0: left alone ---
    // unused: a byte always FF there
    struct {
        uint32_t at;
        int lives, unused, cont, level, time, show;
    } kept;

    // --- the turning drawing behind MISSION ALL OVER (margin/spin.h); face 0: none ---
    // Its two pictures in the program; the first tile of the column they share
    struct {
        uint32_t face[2];
        int tile, loose;
    } box;

    // (loose: no such column and no table of the pictures; face holds each one's first tile, 17 columns of 13 in a row)
    // --- the text layer ---
    int fade[2]; // first and last tile of the dither the engine wipes the picture with
    // --- menus ---
    // Soldier Select: how many of the picture's outer pixels are mirrored back and forth
    int mirrorSides;

    // Game Over: the lit sand's height, and how far it reaches past each side
    struct {
        int line, left, right;
    } soil;

    // --- short soldiers cut at the right edge, completed from the same pose seen whole (margin/actor.h) ---
    // sprites (exclusive), palettes (inclusive), highest line, last scroll x
    struct {
        int after, before, palFrom, palTo, top, maxWorld;
    } soldier;
};
} // namespace margin
