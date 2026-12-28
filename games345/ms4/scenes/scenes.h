// SPDX-License-Identifier: GPL-3.0-only
// Metal Slug 4's scene hooks (margin/scenes.h): its three pages without scrolling layers, the airship's flash and what
// stands ahead.
#pragma once
#include "airship.h"
#include "ends.h"
#include <cmath>

namespace ms4 {
struct Scenes : margin::NoScenes {
    // Kept from picture to picture
    static inline thread_local uint64_t shown60 = 0;
    static inline thread_local int open60 = 0;

    // Each page is known by the map its scroll record names while that record's ring stands still across the screen
    static void menus(const margin::Screen &screen, margin::Fill &fill) {
        if (!screen.ram) return;
        auto page = [&](int record, uint32_t map, int first, int x) {
            const uint32_t o = margin::game.scroll[record];
            const uint16_t *v = screen.v;
            return margin::detail::rl(screen.ram, o + margin::game.at.map) == map &&
                margin::detail::rw(screen.ram, o + margin::game.at.first) + 1 == first &&
                (v[0x8200 + first] & 127) == 33 && (v[0x8200 + first + 19] & 127) == 33 &&
                (v[0x8400 + first] >> 7) == (x & 511) && (v[0x8400 + first + 19] >> 7) == ((x + 304) & 511);
        };
        // The title: known by its panel's own tiles, as the picture stays up two frames after the game has let go of
        // the record
        const uint32_t panel = margin::detail::resolve(screen.prog, margin::detail::pl(screen.prog, 0x8f576));
        bool title = (screen.v[0x8200 + 34] & 127) == 33 && (screen.v[0x8400 + 33] >> 7) == 0 &&
            (screen.v[0x8400 + 52] >> 7) == 304;
        for (int c = 1; c < 20 && title; c++)
            for (int r = 0; r < 14 && title; r++)
                title = screen.v[64 * (33 + c) + 2 * r] == margin::detail::pw(screen.prog, panel + 4u * (16 * c + r));
        fill.title = fill.panel = title;
        if (page(0, 0xaef32, 289, 0)) fill.select = true; // How to Play: its backdrop's own edges, turned round
        // Soldier Select stands one pixel to the left. Its picture stays up for a while after the mission's own map is
        // named (about 60 frames when the mission starts at its boss): known then by its strips, which are still the
        // same.
        auto &shown = shown60;
        uint64_t now = 0xCBF29CE484222325ull;
        for (int n = 285; n < 305; n++) {
            now = (now ^ (screen.v[0x8400 + n] >> 7)) * 0x100000001B3ull;
            now = (now ^ (screen.v[0x8200 + n] & 127)) * 0x100000001B3ull;
            for (int r = 0; r < 14; r++) now = (now ^ screen.v[64 * n + 2 * r]) * 0x100000001B3ull;
        }
        const bool own = page(0, 0x75468, 285, -1);
        if (own) shown = now;
        if (own || now == shown) {
            fill.select = true;
            fill.end = 319;
        }
    }

    // The harbour road of Mission 2's ride: nothing follows its two maps, which come round again
    static bool goesRound(uint32_t base, int x) { return (base == 0x1219dc || base == 0x1221dc) && x <= -40; }

    // Mission 2's rope bridge (rows 8 to 10 from column 221 on): when it is smashed the game takes away only the part
    // it shows, so what is gone in the last column on screen is gone beyond it too
    static bool smashed(const margin::Pick &pick, int r) {
        if (pick.l.base != 0x1229dc || pick.c < 221 || r < 8 || r > 10) return false;
        const int edge = pick.x < 160 ? (8 - pick.l.X + 15) >> 4 : (296 - pick.l.X) >> 4;
        if (edge < 0 || edge >= pick.l.w) return false;
        const size_t at = size_t(edge) * margin::kR + r;
        return pick.l.seen[at] && !pick.l.tile[at] &&
            margin::detail::pw(pick.prog, pick.l.base + 4u * (uint32_t(edge) * pick.l.h + r));
    }

    // Mission 3's slope: pieces 20 columns wide and a whole turn of the sprites' height tall, each four rows below the
    // one before. The next one comes in with its top inside the picture: above it is nothing yet, not its own foot come
    // round.
    static constexpr uint32_t kSlope = 0x114644;

    static bool isBackdrop(uint32_t base) { return base != kSlope; }

    // Mission 3's cave begins one column in: its map's first is empty and the camera never comes to it
    static bool startsLate(uint32_t base) { return base == 0x107b1c; }

    // Mission 3's slope begins at the mouth of the cave the player comes out of: it closes at the scroll's very start,
    // so what follows is the rock around it (the map's own plain rock), and only the snow and the wall above go on
    // turned round
    static int pastLeft(margin::Pick &pick) {
        // Mission 5: the deck begins at the bow of a deckhouse, its door 32 pixels in. Turned round, its plate would
        // show a second door past it: there the plate's own last 8 plain pixels go on instead
        if (pick.l.base == 0x15b16c && pick.u < -32) {
            const int k = 24 + (-1 - pick.u & 7), r = margin::detail::rowat(pick.line, pick.l.oy, pick.l.h);
            if (r < 5 || r >= pick.l.h) return margin::kPass;
            pick.word(pick.l.base + 4u * (uint32_t(k >> 4) * pick.l.h + r));
            pick.px = k & 15;
            pick.py = (pick.line - pick.l.oy) & 15;
            return true;
        }
        if (pick.l.base != 0x113684) return ends::past(pick);
        const int r = margin::detail::rowat(pick.line, pick.l.oy, pick.l.h);
        if (r < 6 || r > 10) return margin::kPass;
        pick.word(pick.l.base + 4u * 3);
        pick.px = pick.u & 15;
        pick.py = (pick.line - pick.l.oy) & 15;
        return true;
    }

    // Mission 5's holds: where the locked door stands the map has a plain grey block (columns 36 and 220 on), bare
    // until the door comes with the old picture. Until then the wall before it goes on there: 48 pixels back, further
    // up as its seams run down to the right
    static bool behindDoor(margin::Pick &pick) {
        const int in = pick.u - (pick.u < 3520 ? 576 : 3520);
        if (pick.l.base != 0x142b5c || pick.x < 304 || in < 0 || in >= 48) return false;
        const int y = 16 * margin::detail::rowat(pick.line, pick.l.oy, pick.l.h) + ((pick.line - pick.l.oy) & 15);
        if (y < 112 || y > 200 + in / 2) return false;
        const int u = pick.u - 48, from = y - 7 - std::max(0, y - 130) * 16 / 62;
        pick.word(pick.l.base + 4u * (uint32_t(u >> 4) * pick.l.h + (from >> 4)));
        pick.px = u & 15;
        pick.py = from & 15;
        return true;
    }

    static bool insteadOfSeen(margin::Pick &pick) {
        if (pick.l.base == kSlope && pick.line < pick.l.oy && pick.l.oy < 256) {
            pick.t = pick.a = 0;
            return true;
        }
        if (!smashed(pick, pick.r)) return false;
        pick.t = pick.a = 0;
        return true;
    }

    // Once that door is gone (its cell in the last column has changed) and the blast is over, whoever runs through it
    // goes behind the post and the wall: in the old picture he leaves over its edge, where they stand
    static void locked(const margin::Look &, margin::Layer &layer) {
        // The deck's masts are no walls: open sea goes on past them
        if (layer.base == 0x15cfec) layer.cut = 1 << 20;
        // The green hall is left through its last arch while the screen fades: past the arch's own pillar stands the
        // wall
        if (layer.base == 0x138acc) layer.cover = {348, 640, 0, 256};
        // Mission 3, the yetis' cave: out behind the rock beside its mouth
        if (layer.base == 0x10b55c) layer.cover = {1257, 1360, 80, 336};
        // The road: into the king's tomb behind its right post
        if (layer.base == 0x132eec) layer.cover = {1984, 2112, 0, 256};
        // The red hall: out behind the stone post at its stairs' top
        if (layer.base == 0x13574c) layer.cover = {1632, 1760, 0, 320};
        // And the wooden galleries behind their next pillar
        if (layer.base == 0x13904c) layer.cover = {1000, 1200, 0, 256};
        if (layer.base != 0x13d04c) return;
        auto &open = open60;
        const size_t at = size_t(55) * margin::kR + 9;
        if (!layer.seen[at] || !layer.tile[at])
            open = 0;
        else
            open = layer.age < 3 ? 120 : open + 1;
        if (open > 76) layer.cover = {904, 1200, 128, 208};
    }

    static int pastRight(margin::Pick &pick) {
        if (behindDoor(pick)) return true;
        if (const int own = ends::past(pick); own != margin::kPass) return own;
        // Mission 4's hall ends with a locked door that is blown open: past its right post (10 pixels, turned round) is
        // the hall's own plain wall, columns 17 to 19 of the same map, not a second door
        if (pick.l.base == 0x13d04c && pick.u >= 16 * 57 + 10 && pick.u < 16 * 60) {
            const int r = margin::detail::rowat(pick.line, pick.l.oy, pick.l.h);
            if (r < 8 || r > 12) return margin::kPass;
            pick.word(pick.l.base + 4u * ((pick.c - 40) * pick.l.h + r));
            pick.px = pick.u & 15;
            pick.py = (pick.line - pick.l.oy) & 15;
            return true;
        }
        // The galleries are left past two pillars, under the EXIT sign: one more like the second (pixels 940 to 1003)
        // stands in front of the way out, down to the bottom; its pattern comes again every 64 lines, 5 pixels further
        // left
        if (pick.l.base == 0x13904c && pick.u >= 1000) {
            int y = (pick.line - pick.l.oy) & 511, u = pick.u - 63;
            for (; y >= 168; y -= 64) u += 5;
            if (u < 947 - (y >> 4) + (y >= 112 && y < 136 ? 4 : 0) || u >= 1008) return false;
            pick.word(pick.l.base + 4u * ((u >> 4) * pick.l.h + (y >> 4)));
            pick.px = u & 15;
            pick.py = y & 15;
            return true;
        }
        // The arch the green hall is left through: its pillar's own face goes on (pixels 340 to 351, turned to and
        // fro), no second arch
        if (pick.l.base == 0x138acc && pick.u >= 352 && margin::detail::rowat(pick.line, pick.l.oy, pick.l.h) >= 8) {
            const int k = (pick.u - 352) % 24, u = k < 12 ? 351 - k : 328 + k,
                      r = margin::detail::rowat(pick.line, pick.l.oy, pick.l.h);
            if (r >= pick.l.h) return false;
            pick.word(pick.l.base + 4u * ((u >> 4) * pick.l.h + r));
            pick.px = u & 15;
            pick.py = (pick.line - pick.l.oy) & 15;
            return true;
        }
        // Mission 3: the cliff's map ends in the middle of the cave's mouth. The bands of the snow above run on
        // up to the right, less and less steep; the shade on the ground runs straight out
        if (pick.l.base == 0x100004 && pick.c >= 59 && pick.c < 62) {
            const int d = pick.u - 944,
                      y = 16 * margin::detail::rowat(pick.line, pick.l.oy, pick.l.h) + ((pick.line - pick.l.oy) & 15);
            const bool ground = y >= 436;
            const int in = ground ? 0 : d / 8, k = 943 - in,
                      to = ground ? y : y + (d * 10 / 16 - d * d / 256 + in * 10 / 16) * std::min(436 - y, 90) / 90;
            if (y < 0 || to >= 16 * pick.l.h) return false;
            pick.word(pick.l.base + 4u * (uint32_t(k >> 4) * pick.l.h + (to >> 4)));
            pick.px = k & 15;
            pick.py = to & 15;
            return true;
        }
        // The waterfall's maps end with two empty columns; the cliff's rock at the scroll's start with column 21: from
        // there they go on turned round
        const bool fall = (pick.l.base == 0x110e04 || pick.l.base == 0x10ed84) && pick.c >= 24;
        const bool cliff = pick.l.base == 0x10b55c && pick.c >= 22 && pick.c < 25 && pick.l.X > -40 &&
            margin::detail::rowat(pick.line, pick.l.oy, pick.l.h) < 17;
        if (fall || cliff) {
            const int c = (fall ? 47 : 43) - pick.c,
                      r = margin::detail::rowat(pick.line, pick.l.oy, pick.l.h);
            if (r < 0 || r >= pick.l.h) return false;
            pick.word(pick.l.base + 4u * (c * pick.l.h + r));
            pick.px = 15 - (pick.u & 15);
            pick.py = (pick.line - pick.l.oy) & 15;
            return true;
        }
        if (pick.c < pick.l.w || !smashed(pick, margin::detail::rowat(pick.line, pick.l.oy, pick.l.h)))
            return margin::kPass;
        pick.t = pick.a = 0;
        pick.px = pick.py = 0;
        return true;
    }

    // The wall in front of Mission 4's boss ends 16 pixels past the picture, with art never meant to be seen behind it,
    // the boss's other arm among it: its last columns go on turned round, before all else. Known by the last strip on
    // screen.
    static void bossWall(const margin::Screen &screen) {
        constexpr uint32_t kLast = 0x38b80a; // That column's nine tiles, then the last one's
        for (int n = 97; n < 381 && fxedge::count < 96; n++) {
            if (screen.v[64 * n] != 0xdbf0 || (screen.v[0x8400 + n] >> 7) != 304 || (screen.v[0x8200 + n] & 127) != 9 ||
                margin::detail::pw(screen.prog, kLast) != 0xdbf0)
                continue;
            for (int c = 0; c < 2 && fxedge::count < 96; c++) {
                auto &e = fxedge::extra[fxedge::count++];
                e = {336 + 16 * c, (-(screen.v[0x8200 + n] >> 7)) & 511, 9, 380, {}};
                for (int r = 0; r < 9; r++) {
                    e.words[2 * r] = margin::detail::pw(screen.prog, kLast + 18 * (1 - c) + 2 * r);
                    e.words[2 * r + 1] = screen.v[64 * n + 1] ^ 1;
                }
            }
            break;
        }
    }

    // Mission 5's submarine: the hull's last column (whole or wrecked: tiles 2800 to 31FF, palette 53) stops straight
    // 16 pixels past the picture, with open sea beside it. Past it the hull is rounded off: that column's own pixels
    // turned round, under a bow line that runs down ever steeper. It takes the column's place, sprite and palette, so
    // it moves and flashes with it.
    static void subTail(const margin::Screen &screen) {
        static thread_local uint8_t made[64 * 48];
        for (int n = 33; n < 381 && fxedge::count < 96; n++) {
            const int t = screen.v[0x8200 + n], x = screen.v[0x8400 + n] >> 7;
            const uint16_t word = screen.v[64 * n], attr = screen.v[64 * n + 1];
            if ((t & 127) != 4 || word < 0x2800 || word >= 0x3200 || attr != 0x5330 || x != 504) continue;
            auto ink = [&](int px, int y) {
                return screen.ink(screen.v[64 * n + 2 * (y >> 4)] | 0x30000u, px, y & 15);
            };
            int top = 0;
            while (top < 64 && !ink(0, top)) top++;
            if (top >= 62) continue;
            const int dark = ink(0, top);
            std::fill_n(made, 64 * 48, uint8_t(0));
            int before = top;
            for (int d = 1; d <= 16; d++) {
                const double u = d / 16.5;
                const int from = top + int(d / 2.0 + 36 * (1 - std::sqrt(1 - u * u)) + 0.5);
                for (int y = from; y < 64; y++)
                    if (ink(d - 1, y))
                        made[48 * y + 16 - d] =
                            uint8_t(y <= from + 1 || y < before + 2 || d == 16 ? dark : ink(d - 1, y));
                before = from;
            }
            auto &e = fxedge::extra[fxedge::count++];
            e = {x - 512 - 16, (-(t >> 7)) & 511, 4, n, {}};
            for (int r = 0; r < 4; r++) {
                e.words[2 * r] = screen.v[64 * n + 2 * r];
                e.words[2 * r + 1] = attr;
            }
            e.made = made;
            break;
        }
    }

    // Mission 6's shaft (and the red one the way out goes through): the wall is one still picture a screen wide, its
    // sides seen at a slant. Turned round, its courses would meet in points. Its outer 24 pixels go on instead, each
    // time 12 lines higher (13 on the right), which is how the courses run; drawn over the turned-round wall, under
    // everything that moves (sprites from 98 on).
    static void shaft(const margin::Screen &screen) {
        static thread_local uint8_t made[2][512 * 48];
        int at = 0;
        for (int n = 65; n < 97 && !at; n++) // Its first column: at x 0, the wall's own tiles in it
            for (int r = 0; r < 32 && (screen.v[0x8400 + n] >> 7) == 0; r += 1)
                if ((screen.v[64 * n + 2 * r] & 0xfc00) == 0x8800 && (screen.v[64 * n + 2 * r + 1] & 0xfc) == 0x40)
                    at = n;
        if (!at || at + 19 > 96) return;
        for (int i = 0; i < 20; i++)
            if ((screen.v[0x8400 + at + i] >> 7) != 16 * i) return;
        const int rows = screen.v[0x8200 + at] & 63, pal = screen.v[64 * (at + 19) + 17] >> 8;
        // The way down, and red, the way out
        if ((rows != 16 && rows != 32) || (pal != 0x11 && pal != 0x1f)) return;
        const int top = (-(screen.v[0x8200 + at] >> 7)) & 511;
        for (int side = 0; side < 2; side++) {
            std::fill_n(made[side], 512 * 48, uint8_t(0));
            for (int d = 1; d <= 40; d++) {
                const int k = (d + 23) / 24, sx = side ? 319 + d - 24 * k : 24 * k - d, n = at + sx / 16;
                for (int y = 0; y < 16 * rows; y++) {
                    // The red picture is 16 rows with the wall's base and the floor in its last four: they stay level
                    // (the base's own 15 pixels again and again), and above its top the courses come again every 96
                    // lines
                    int line = rows == 16 && y >= 192 ? y : y - k * (side ? 13 : 12);
                    const bool base = rows == 16 && y >= 192;
                    const int px = base ? (side ? 305 + (d - 1) % 15 : 14 - (d - 1) % 15) : sx,
                              m = base ? at + px / 16 : n;
                    if (rows == 32)
                        line &= 511;
                    else
                        while (!base && line < 32) line += 96; // A platform is painted into its top
                    // Lines 320 and on have doorways and platforms painted into the wall: copied, they come as stepped
                    // slabs. The wall goes on with the plain courses, which come again every 96 lines from line 128
                    if (rows == 32 && line >= 320) line = 128 + (line - 128) % 96;
                    // The red one's lower doorways
                    if (rows == 16 && y < 192 && line >= 128) line = 32 + (line - 32) % 96;
                    const int r = line >> 4;
                    const uint16_t a = screen.v[64 * m + 2 * r + 1];
                    made[side][48 * y + (side ? d - 1 : 48 - d)] =
                        uint8_t(screen.ink(screen.v[64 * m + 2 * r] | (a & 0xf0u) << 12,
                            a & 1 ? 15 - (px & 15) : px & 15, a & 2 ? 15 - (line & 15) : line & 15));
                }
            }
            auto &e = fxedge::extra[fxedge::count++];
            e = {side ? 320 : -48, top, rows, 97, {}};
            const int n = at + (side ? 19 : 0);
            for (int r = 0; r < rows; r++) {
                e.words[2 * r] = screen.v[64 * n + 2 * r];
                e.words[2 * r + 1] = uint16_t(screen.v[64 * n + 2 * r + 1] & ~3u);
            }
            e.made = made[side];
        }
    }

    // Mission 6's last hall: the glass lift the player steps out of is taken away as soon as the old picture has passed
    // it, and the hole in the floor it stands over shows. It stays in its place (columns 2 to 5 of the hall's map)
    // until the wide picture has passed it too.
    static void lift(const margin::Screen &screen) {
        static constexpr uint16_t kGlass[4][7] = {{0xdeb2, 0xdeb3, 0xdeb4, 0xdeb4, 0xdeb5, 0xdeb6, 0},
            {0xdeac, 0xdead, 0xdeae, 0xdeae, 0xdeaf, 0xdeb0, 0xdeb1},
            {0xdea6, 0xdea7, 0xdea8, 0xdea8, 0xdeb7, 0xdeb8, 0xdeab},
            {0xdea0, 0xdea1, 0xdea2, 0xdea3, 0xdea4, 0xdea5, 0}};
        // The glass's palette, as the game last had it (0x46 or 0x53, as the hall is come to); its foot has the two
        // before it
        static thread_local uint16_t palette = 0x4600;
        const margin::Layer *hall = nullptr;
        for (int i = 0; i < margin::fill.n; i++)
            if (margin::fill.L[i].ok && margin::fill.L[i].base == 0x17de54) hall = &margin::fill.L[i];
        if (!hall || hall->X + 96 <= -48) return;
        // still there
        for (int n = 33; n < 381; n++)
            if ((screen.v[0x8200 + n] & 127) == 7 && screen.v[64 * n] == kGlass[3][0]) {
                palette = screen.v[64 * n + 1] & 0xff00;
                return;
            }
        if (hall->X + 80 >= 0) return;
        auto put = [&](int x, int y, int rows, int slot, uint16_t attr) -> uint16_t * {
            if (fxedge::count >= 96) return nullptr;
            auto &e = fxedge::extra[fxedge::count++];
            e = {hall->X + x, (y + hall->oy - 480) & 511, rows, slot, {}};
            for (int r = 0; r < rows; r++) e.words[2 * r + 1] = attr;
            return e.words;
        };
        for (int c = 0; c < 4; c++) {
            if (auto *w = put(32 + 16 * c, 128, 7, 324, palette | 0x11))
                for (int r = 0; r < 7; r++) w[2 * r] = kGlass[c][r];
            if (auto *w = put(32 + 16 * c, 224, 2, 342, palette - 0x1f0))
                w[0] = uint16_t(0xdf0b + 2 * c), w[2] = uint16_t(0xdf0c + 2 * c);
            if (auto *w = put(32 + 16 * c, 208, 1, 346, palette - 0xf0)) w[0] = uint16_t(0xdf07 + c);
        }
        if (auto *w = put(72, 160, 4, 338, palette | 0x11)) w[0] = 0xdee2, w[2] = 0xded3, w[4] = 0xded4, w[6] = 0xdee3;
    }

    static void objects(const margin::Screen &screen) {
        if (screen.line == screen.first)
            airship::ownOnly(), bossWall(screen), subTail(screen), shaft(screen), lift(screen);
    }

    static void recolour(const margin::Screen &screen, fxedge::Extra *extra, int n) {
        airship::recolour(screen, extra, n);
    }
};
} // namespace ms4
