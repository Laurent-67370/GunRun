// SPDX-License-Identifier: GPL-3.0-only
// Where the general code asks for a game's exceptions. Each hook below does nothing; a game's games/<game>/scenes.h
// has a struct derived from NoScenes that hides the ones it needs (settled when compiled: no virtual calls). Hooks read
// the game and never write to it: they may change only what is drawn.
#pragma once
#include "links.h"
#include "screen.h"
#include "../../margin/extras.h"
#include "preclip.h"
#include <string>

namespace margin {
// A record in work RAM that names a map and a ring of sprites, and that ring's strips now (lock.h)
struct Look {
    const uint8_t *ram;
    const std::vector<uint8_t> &prog;
    const uint16_t *v;
    int kFirst;
    Fill &f;
    int &count;
    uint32_t obj, d, base; // The record, its descriptor, its map
    // The ring's first sprite; the map's columns and rows; a map with nothing in it
    int first, w, h;
    bool blank;
    detail::Strip st[32];
    int ns;

    // A layer shown straight from the map as placed: no memory of what the game drew over it
    Layer &add(uint32_t map, int width, int height, int X, int oy) {
        Layer &layer = f.L[count++];
        layer.key = 0;
        layer.base = map;
        layer.first = first;
        layer.w = width;
        layer.h = height;
        layer.X = X;
        layer.oy = oy;
        layer.ok = true;
        layer.terrain = true;
        layer.missed = 0;
        return layer;
    }
};

// A margin pixel whose cell is being asked for (cell.h): u from the map's left end, its column c and row r; the answer
// is the cell's tile and attribute word and the pixel in it
struct Pick {
    const Layer &l;
    const std::vector<uint8_t> &prog;
    int x, line, u, c, r;
    uint16_t &t;
    uint16_t &a;
    int &px;
    int &py;

    void word(uint32_t p) {
        t = detail::pw(prog, p);
        a = detail::pw(prog, p + 2);
    }
};

constexpr int kPass = -1; // "nothing special here": the general rule goes on

struct NoScenes {
    // --- finding the layers, once a frame (lock.h), in this order ---
    // First of all: pages without scrolling layers. Sets f.title, f.select.
    static void menus(const Screen &, Fill &) {}

    // A record whose layer has to be placed in the game's own way. True: dealt with, locked or not.
    static bool lockFirst(Look &) { return false; }

    // False for a map 20 columns wide that is no still picture one screen wide.
    static bool isBackdrop(uint32_t) { return true; }

    // True for a 32-column map known to come round again even when the strips do not show its join.
    static bool wraps(uint32_t) { return false; }

    // The same, told from its record too: where column 0 stands (what is left of it may still be the map before)
    static bool goesRound(uint32_t, int) { return false; }

    // The strips' own x for the map's first column (X) is known. True: locked in the game's own way.
    static bool lockAt(Look &, int) { return false; }

    // True where a map's empty first columns are never shown: the scroll starts at its first art (Layer::lead).
    static bool startsLate(uint32_t) { return false; }

    // More maps beside this one than its links tell of.
    static void moreSections(const Look &, int, detail::Section *, int &) {}

    // A layer has just been locked; may set l.mark and l.cover.
    static void locked(const Look &, Layer &) {}

    // All layers are found (count of them): what follows from which ones, as f.page and f.whole.
    static void found(const std::vector<uint8_t> &, Fill &, int) {}

    // --- a margin pixel's cell (cell.h) ---
    // A layer added with Look::add: the map, column and line in it to read instead; turned: that cell mirrored.
    static void window(const Layer &, uint32_t &, int &, int &, int &, bool &) {}

    // Up to 48 pixels left of the map. kPass, or whether there is a cell.
    static int pastLeft(Pick &) { return kPass; }

    // At or past the map's first column, before its end is looked at. kPass, or whether there is a cell.
    static int pastRight(Pick &) { return kPass; }

    // A cell inside the map that is known better than by what the game was seen to draw there. True: answered.
    static bool insteadOfSeen(Pick &) { return false; }

    // A cell inside the map the game has not been seen to change, before the map is read. True: answered.
    static bool insteadOfMap(Pick &) { return false; }

    // A pixel of the layer that is drawn art: -1 none, 0 nothing there, else its palette index.
    static int drawn(const Screen &, const Layer &, int) { return -1; }

    // --- objects ---
    // Before each line's sprites: objects to carry on past the edge, added to fxedge::extra.
    static void objects(const Screen &) {}

    // A column cut off at the edge that the game never means to show.
    static bool neverShown(const preclip::Column &) { return false; }

    // The clipped columns that are to be drawn on this line, n of them: their palettes may be corrected.
    static void recolour(const Screen &, fxedge::Extra *, int) {}

    // --- the picture put together (compose.h) ---
    // A page whose sides are drawn whole, from the live pixel there. True: answered.
    static bool page(int, int, uint32_t, uint32_t &) { return false; }

    // The colours of that page's sides, on every line: colour(palette index, screen x).
    template <class Colour> static void pageColours(int, Colour) {}

    // --- layers no map was found for (streams.h, compose.h, warm.h) ---
    // A loose object's pixel that belongs to the near layer: the layer's own pixel, or that object's.
    template <class Streams> static int props(const Streams &, int, int, int p) { return p; }

    // The far layer is one of tall trees, to be repeated in one piece.
    static bool tallTrees(int, int) { return false; }

    // The controls of the hidden second run that learns the scenery ahead (as --press options); empty: no such run.
    static std::wstring rehearsal() { return {}; }
};
} // namespace margin
