// SPDX-License-Identifier: GPL-3.0-only
// The engine's maps joined to each other: found once from the ROM, so the neighbour of the map on screen can be drawn
// before the game loads it.
#pragma once
#include "rom.h"

namespace margin::detail {
// A long scroll is several maps end to end. A layer's record names the one being loaded, with the scroll's column and
// row it starts at (+32, +34). A map's node is a 4, its descriptor (map, map, w, h, table), then links to the nodes
// beside it: {op, 0, side, dx, dy, node}, op 8 side 100 = to the left, op C side with 200 = to the right, FFFF ends
// them. Most scrolls only ever go right and link only that way, so the map before one is found from the links into it.
// part: maps joined only after a climb have a different one
struct Section {
    uint32_t base;
    int w, h, C, R, lo, hi;
    bool blank;
    int part = 0;
};

struct Link {
    uint32_t from, to;
    int dx, dy;
    bool climb;
};

constexpr int kSec = 10;

struct Node {
    uint32_t base;
    int w, h;
    bool blank;
};

inline bool node(const std::vector<uint8_t> &program, uint32_t a, Node &o) {
    if (a < game.nodesFrom || a >= game.nodesTo || (a & 1) || pw(program, a) != game.nodeKind) return false;
    const uint32_t m = pl(program, a + 2);
    o = {0, pw(program, a + 10), pw(program, a + 12), !m || m == 0xFFFFFFFF};
    if (o.w < 1 || o.w > 4096 || o.h < 1 || o.h > kR) return false;
    if (o.blank) return true; // A stretch with nothing in this layer
    if ((m >> 16) >= game.banks) return false;
    o.base = resolve(program, m);
    return o.base + 4u * o.w * o.h <= program.size();
}

// A link may lead to the few words before a node that set the scroll up for it (Metal Slug 4's harbour road: 6 or 8
// bytes)
inline uint32_t behind(const std::vector<uint8_t> &program, uint32_t a) {
    Node o;
    if (a < game.nodesFrom || a >= game.nodesTo || (a & 1) || node(program, a, o)) return a;
    for (int d = 6; d <= 8; d += 2)
        if (node(program, a + d, o)) return a + d;
    return a;
}

inline const Link *rightof(const std::vector<Link> &all, uint32_t a) {
    for (const auto &k : all)
        if (k.from == a) return &k;
    return nullptr;
}

inline const Link *leftof(const std::vector<Link> &all, uint32_t a) { // Only when one map alone leads here
    const Link *one = nullptr;
    for (const auto &k : all)
        if (k.to == a) {
            if (one) return nullptr;
            one = &k;
        }
    return one;
}

inline const std::vector<Link> &links(const std::vector<uint8_t> &program) {
    static std::vector<Link> all;
    static bool done = false;
    if (done) return all;
    done = true;
    for (uint32_t a = game.nodesFrom; a < game.nodesTo; a += 2) {
        Node o, t;
        if (pw(program, a) != game.nodeKind || !node(program, a, o)) continue;
        // An entry with op 10 and no side leads to another list (what follows a climb that ends here)
        uint32_t q = a + 18;
        bool climb = false;
        for (int i = 0; i < 8 && pw(program, q) != 0xFFFF; i++) {
            if (pw(program, q) > 0x20 || (pw(program, q) & 3) || pw(program, q + 2)) break;
            uint32_t to = pl(program, q + 10);
            if (pw(program, q) == game.right.op && (pw(program, q + 4) & game.right.side)) to = behind(program, to);
            if (pw(program, q) == game.right.op && (pw(program, q + 4) & game.right.side) && node(program, to, t)) {
                // side 400: the two maps' bottom rows are level, not their top ones
                all.push_back({a, to, s16(pw(program, q + 6)),
                    s16(pw(program, q + 8)) + (pw(program, q + 4) & game.levelBottom ? t.h - o.h : 0), climb});
                break;
            }
            if (pw(program, q) == game.follow && !pw(program, q + 4) && to >= game.nodesFrom && to < game.nodesTo &&
                !(to & 1))
                q = to, climb = true;
            else
                q += 14;
        }
    }
    return all;
}

// Shafts go on downwards the same way: op 14 side 800 leads to the map below, whose row number is the upper one's less
// its height plus the link's dy. The node of the map above this one, or 0
inline const std::vector<Link> &drops(const std::vector<uint8_t> &program) {
    static std::vector<Link> all;
    static bool done = false;
    if (done) return all;
    done = true;
    for (uint32_t a = game.nodesFrom; a < game.nodesTo; a += 2) {
        Node o, t;
        if (pw(program, a) != game.nodeKind || !node(program, a, o)) continue;
        for (uint32_t q = a + 18, i = 0; i < 8 && pw(program, q) != 0xFFFF; i++, q += 14) {
            if (pw(program, q) > 0x20 || (pw(program, q) & 3) || pw(program, q + 2)) break;
            const uint32_t to = pl(program, q + 10);
            if (pw(program, q) == game.down.op && (pw(program, q + 4) & game.down.side) && node(program, to, t)) {
                all.push_back({a, to, s16(pw(program, q + 6)), s16(pw(program, q + 8)), false});
                break;
            }
        }
    }
    return all;
}

inline uint32_t above(const std::vector<uint8_t> &program, uint32_t a) {
    const Link *link = leftof(drops(program), a);
    return link ? link->from : 0;
}

inline int sections(const std::vector<uint8_t> &program, uint32_t d, Section *out) {
    int n = 1;
    if (pw(program, d - 2) != game.nodeKind) return n;
    const auto &all = links(program);
    Node o;
    Section at = out[0];
    uint32_t a = d - 2;
    for (int i = 0; i < 3 && n < kSec; i++) { // To the right
        const Link *link = rightof(all, a);
        if (!link || !node(program, link->to, o)) break;
        Section s{o.base, o.w, o.h, at.C + at.w + link->dx, at.R + link->dy, 0, o.w, o.blank, at.part + link->climb};
        s.lo = std::max(0, at.C + at.w - s.C);
        if (s.lo >= s.hi) break;
        out[n++] = at = s;
        a = link->to;
    }
    at = out[0];
    a = d - 2;
    for (int i = 0; i < 2 && n < kSec; i++) { // above
        const Link *link = leftof(drops(program), a);
        if (!link || !node(program, link->from, o)) break;
        out[n++] = at = Section{o.base, o.w, o.h, at.C - link->dx, at.R + o.h - link->dy, 0, o.w, o.blank, at.part};
        a = link->from;
    }
    at = out[0];
    a = d - 2;
    for (int i = 0; i < 1 && n < kSec; i++) { // below
        const Link *link = rightof(drops(program), a);
        if (!link || !node(program, link->to, o)) break;
        out[n++] = at = Section{o.base, o.w, o.h, at.C + link->dx, at.R - at.h + link->dy, 0, o.w, o.blank, at.part};
        a = link->to;
    }
    at = out[0];
    a = d - 2;
    for (int i = 0; i < 3 && n < kSec; i++) { // To the left
        const Link *link = leftof(all, a);
        if (!link || !node(program, link->from, o)) break;
        Section s{o.base, o.w, o.h, at.C - o.w - link->dx, at.R - link->dy, 0, o.w, o.blank, at.part - link->climb};
        s.hi = std::min(o.w, at.C - s.C);
        if (s.hi <= 0) break;
        out[n++] = at = s;
        a = link->from;
    }
    return n;
}
} // namespace margin::detail
