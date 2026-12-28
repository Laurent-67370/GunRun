// SPDX-License-Identifier: GPL-3.0-only
// Where a map ends inside the wide picture and the general rule (its last columns turned round) shows as a pattern: a
// few of those pixels, then another stretch of the same map, joined along the least visible cut (Metal Slug 5's ends.h,
// with stretches from further down the map as well, and one zone taking over from another along such a cut too). Worked
// out beforehand by tools/ends4.py, so it stands as still as the map itself. All of it is the map's own art.
#pragma once
#include "../margin/scenes.h"

namespace ms4::ends {
// Rows top..to: past the cut, the map's pixel `from` in from the end, onward or (turned) backward, `down` lines further
// down, going round in rows lo..hi. cut: how many pixels are turned round on each line; edge: for each column past the
// end, how many lines below `top` this zone takes over from the one before it (both from 'A' up; none written: at
// once).
struct Zone {
    int16_t top, to, from;
    bool turned;
    int16_t down, lo, hi;
    const char *cut;
    const char *edge;
};

// A map; its right end or its left; the first pixel past its art there
struct End {
    uint32_t map;
    bool right;
    int edge, zones;
    Zone zone[5];
};

constexpr End table[] = {
#include "ends.inc"
};

inline int past(margin::Pick &pick) {
    const auto &l = pick.l;
    for (const auto &entry : table) {
        if (entry.map != l.base) continue;
        const int v = entry.right ? pick.u - entry.edge : entry.edge - 1 - pick.u;
        if (v < 0 || v >= 48) continue;
        const int r = margin::detail::rowat(pick.line, l.oy, l.h);
        if (r < 0 || r >= l.h) return false;
        const int y = 16 * r + ((pick.line - l.oy) & 15);
        const Zone *zone = nullptr;
        for (int i = 0; i < entry.zones; i++) {
            const Zone &q = entry.zone[i];
            if (y >= 16 * q.top && y < 16 * q.to && (!zone || !*q.edge || y - 16 * q.top >= q.edge[v] - 'A')) zone = &q;
        }
        if (!zone) continue;
        int at = v, line = y;
        if (v >= zone->cut[y - 16 * zone->top] - 'A') {
            at = zone->turned ? zone->from + 1 + v : zone->from - 1 - v;
            const int lo = 16 * zone->lo, n = 16 * zone->hi - lo;
            line = lo + ((y + zone->down - lo) % n + n) % n;
        }
        const int size = entry.right ? entry.edge : 16 * l.w - entry.edge;
        at = at < 0 ? 0 : at < size ? at : size - 1;
        at = entry.right ? entry.edge - 1 - at : entry.edge + at;
        pick.word(l.base + 4u * (uint32_t(at >> 4) * l.h + (line >> 4)));
        pick.px = at & 15;
        pick.py = line & 15;
        return true;
    }
    return margin::kPass;
}
} // namespace ms4::ends
