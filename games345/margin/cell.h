// SPDX-License-Identifier: GPL-3.0-only
// What stands at a margin pixel of a locked layer: the cell of its map, or what goes on past the map's end.
#pragma once
#include "lock.h"

namespace margin {
// The cell at sprite x / line for layer l: false if outside its map
inline bool cell(
    const Layer &layer, const std::vector<uint8_t> &prog, int x, int line, uint16_t &t, uint16_t &a, int &px, int &py) {
    // M5's last boss: the sky ripples
    if (layer.mirror && line < 256) line -= fill.sway[&layer - fill.L.data()][line];
    if (layer.away) return false;
    const int u = x - layer.X;
    if (layer.repeat) {
        const int c = ((u + 1024) >> 4) & 15, y = (line - layer.oy) & 511;
        t = layer.qt[c][y >> 4];
        a = layer.qa[c][y >> 4];
        px = u & 15;
        py = y & 15;
        return true;
    }
    if (layer.mirror) {
        int c = (x + 512) / 16 - 32;
        const bool turned = c < 0 || c > 19;
        if (c < 0)
            c = -1 - c;
        else if (c > 19)
            c = 39 - c;
        if (c > 3 && c < 16) return false;
        if (c > 3) c -= 12;
        const int y = (line - layer.my[c]) & 511;
        if (y >= 16 * layer.mrows[c]) return false;
        t = layer.mt[c][y >> 4];
        a = layer.ma[c][y >> 4];
        py = y & 15;
        px = x & 15;
        if (turned) px = 15 - px;
        return true;
    }
    if (layer.terrain) {
        int col = (u + 512) / 16 - 32, y = line - layer.oy, height = layer.h;
        uint32_t map = layer.base;
        if (layer.loop) col = (col % layer.w + layer.w) % layer.w;
        bool turned = false;
        Scene::window(layer, map, col, y, height, turned);
        if (col < 0 || col >= layer.w || y < 0 || y >= height * 16) return false;
        const uint32_t p = map + 4u * (col * height + y / 16);
        t = detail::pw(prog, p);
        a = detail::pw(prog, p + 2);
        px = u & 15;
        py = y & 15;
        if (turned) px = 15 - px;
        return true;
    }
    Pick pick{layer, prog, x, line, u, u >> 4, 0, t, a, px, py};
    if (u < 0 && u >= -48)
        if (const int own = Scene::pastLeft(pick); own != kPass) return own;
    // A scroll that begins inside the wide picture (the camera at its very start): its first columns, turned round
    if (layer.head && u < 16 * layer.lead && u >= 16 * layer.lead - 48 && layer.w >= 3) {
        const int k = 32 * layer.lead - 1 - u, r = detail::rowat(line, layer.oy, layer.h);
        if (r < 0 || r >= layer.h) return false;
        const size_t at = size_t(k >> 4) * kR + r;
        const uint32_t p = layer.base + 4u * (uint32_t(k >> 4) * layer.h + r);
        t = layer.seen[at] ? layer.tile[at] : detail::pw(prog, p);
        a = layer.seen[at] ? layer.attr[at] : detail::pw(prog, p + 2);
        px = k & 15;
        py = (line - layer.oy) & 15;
        return true;
    }
    if (u < 0) return false;
    const int c = u >> 4;
    if (const int own = Scene::pastRight(pick); own != kPass) return own;
    // A scroll that ends inside the wide picture: its last columns, turned round
    const bool tail = layer.tail && c >= layer.w && c < layer.w + 3 && layer.w > 3;
    if (!tail && (c < layer.lo || c >= layer.hi)) return false;
    const int vv = (line - layer.oy) & 511, r = detail::rowat(line, layer.oy, layer.h);
    if (r < 0 || r >= layer.h) return false;
    px = u & 15;
    py = vv & 15;
    if (tail) {
        const int k = 2 * layer.w - 1 - c;
        const size_t at = size_t(k) * kR + r;
        const uint32_t p = layer.base + 4u * (uint32_t(k) * layer.h + r);
        t = layer.seen[at] ? layer.tile[at] : detail::pw(prog, p);
        a = layer.seen[at] ? layer.attr[at] : detail::pw(prog, p + 2);
        px = 15 - px;
        return true;
    }
    pick.r = r;
    if (Scene::insteadOfSeen(pick)) return true;
    const size_t at = size_t(c) * kR + r;
    if (layer.seen[at]) {
        t = layer.tile[at];
        a = layer.attr[at];
        return true;
    }
    if (Scene::insteadOfMap(pick)) return true;
    // A column the game never showed this play, next to one it has changed: the change (a wall brought down)
    // reaches past the columns the game drew, so the row stays as the nearest column it did show
    // Only behind the camera (left): columns ahead are ones the game will still draw from its map.
    if (!layer.obs[at] && x < 160) {
        const int toward = 1;
        for (int d = 1; d <= 4; d++) {
            const int n = c + toward * d;
            if (n < 0 || n >= layer.w) break;
            const size_t nb = size_t(n) * kR + r;
            if (!layer.obs[nb]) continue;
            if (layer.seen[nb] && layer.wrecked[n]) {
                t = 0;
                a = 0;
                return true;
            }
            break;
        }
    }
    const int src = c;
    const uint32_t p = layer.base + 4u * (uint32_t(src) * layer.h + r);
    t = detail::pw(prog, p);
    a = detail::pw(prog, p + 2);
    return true;
}
} // namespace margin
