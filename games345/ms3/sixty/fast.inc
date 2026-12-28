// The second copy's quicker way to the same margins (the game's own drawing keeps its own). Inside neogecomp60, before
// ShowLine. A scenery layer's margin pixels are looked up in its map once for every row of cells (16 lines) instead of
// on every line: between them only the line within the tile goes on. Layers for which that is not so (still backdrops
// turned round, places past the end of a map, the ship's bow, rock.h, the pyramid) are drawn as the game's copy draws
// them.
namespace fast60 {
struct Slot {
    const uint8_t *data;
    uint16_t pens;
    uint8_t px, turn;
    bool there;
};

struct Rows {
    bool plain = false, sky = false, any = false, off = false;
    int line = -9;
    uint8_t anim = 0;
    Slot at[2 * ms3rom::kS];
};

static Rows rows[ms3rom::kL];

static int pad() {
    static const int p = ext_view(ms3edge::width(), 304).pad;
    return p;
}

inline bool shown(int sx) { return sx >= -pad() && sx < 320 + pad(); }

// Is a margin pixel that is shown at the map's pixels from..to-1?
inline bool touch(const ms3rom::Layer &layer, int from, int to) {
    return (8 - layer.X > from && -pad() - layer.X < to) || (320 + pad() - layer.X > from && 312 - layer.X < to);
}

static bool plain(const ms3rom::Layer &layer) {
    if (layer.mirror || layer.base == 0x310000 || (layer.terrain && layer.base == 0x2295d8)) return false;
    if ((layer.base == 0x420000 || layer.base == 0x290000) && touch(layer, 16 * 102, 16 * 105)) return false;
    for (const auto &e : ms3rom::ends)
        if (e.on && e.base == layer.base && touch(layer, e.from, e.to)) return false;
    if (layer.base == 0x317b3c && touch(layer, -48, 64)) return false;
    return layer.base != 0x433b84 || !touch(layer, -48, 0);
}

// false: not a layer for this
template <class Colour>
static bool line(int i, int row, int scan, const uint8_t *sprites, uint32_t tiles, uint32_t mask, bool off,
    uint8_t anim, const std::vector<uint8_t> &prog, Colour colour) {
    auto &F = ms3rom::fill;
    const auto &layer = F.L[i];
    Rows &r = rows[i];
    uint32_t *to = F.rgb[i][row];
    if (!layer.ok || !sprites) return false;
    const int py = (scan - layer.oy) & 15;
    if (!row) r.plain = plain(layer), r.sky = layer.base == 0x235d40 && layer.first == 1;
    if (!r.plain) return false;
    if (!row || !py || scan != r.line + 1 || off != r.off || anim != r.anim) {
        r.off = off;
        r.anim = anim;
        r.any = false;
        for (int j = 0; j < 2 * ms3rom::kS; j++) {
            const int sx = ms3rom::unslot(j);
            Slot &slot = r.at[j];
            slot.data = nullptr;
            slot.there = false;
            uint16_t lo, attr;
            int px, y;
            if (!shown(sx) || !ms3rom::cell(layer, prog, sx, scan, lo, attr, px, y)) continue;
            if (y != py) {
                r.plain = false;
                return false;
            }
            uint32_t tile = lo | uint32_t(attr & 0xF0) << 12;
            if (!off) {
                if (attr & 8)
                    tile = (tile & ~7u) | (anim & 7);
                else if (attr & 4)
                    tile = (tile & ~3u) | (anim & 3);
            }
            if (tile >= tiles) tile &= mask;
            r.any = slot.there = true;
            slot.turn = attr & 2 ? 15 : 0;
            slot.px = uint8_t(attr & 1 ? 15 - px : px);
            slot.pens = uint16_t((attr >> 8) << 4);
            slot.data = tile < tiles ? sprites + size_t(tile) * 128 : nullptr;
        }
    }
    r.line = scan;
    if (!r.any) {
        std::fill_n(to, 2 * ms3rom::kS, 0u);
        return true;
    }
    uint8_t ink[16];
    const uint8_t *had = nullptr;
    int turn = 0;
    for (int j = 0; j < 2 * ms3rom::kS; j++) {
        const Slot &slot = r.at[j];
        uint32_t out = 0;
        if (slot.there) {
            if (slot.data && (slot.data != had || slot.turn != turn))
                inks60(had = slot.data, py ^ (turn = slot.turn), ink);
            const int c = slot.data ? ink[slot.px] : 0;
            if (c)
                out = colour(slot.pens | c, j < ms3rom::kB) | 0xff000000u;
            else if (r.sky)
                out = colour(0xFFF, false) | 0xff000000u;
        }
        to[j] = out;
    }
    return true;
}
} // namespace fast60
