// Metal Slug 5's inert scenery (margin/stands.inc). Rows made from the cartridge's lists and checked by a program.
namespace stands {
constexpr uint32_t kCamera = 0xd418, kPalettes = 0x4d92;

inline bool coloured(const uint8_t *ram, int slot, uint16_t colours) {
    return w(ram, kPalettes + 16 * slot + 12) == colours;
}

inline unsigned p(const NeoGeo &b, uint32_t a) { return unsigned(b.program[a] << 8 | b.program[a + 1]); }

// Colour i of palette n in the cartridge
inline uint16_t shade(const NeoGeo &b, unsigned n, int i) {
    const uint32_t at = (p(b, 0x200004) << 16 | p(b, 0x200006)) + 32 * n + 2 * i;
    return uint16_t(p(b, (p(b, 0x200008) << 16 | p(b, 0x20000a)) + int16_t(uint16_t(2 * p(b, at)))));
}

// A row's colours from the cartridge, as far faded as the first palette of the scene's is
inline bool colours(const NeoGeo &b, const Row &row, uint32_t *rgb) {
    const uint8_t *ram = b.ram.data();
    const uint16_t *now = b.video.s.palette[b.video.s.paletteBank];
    const auto bright = [](unsigned c) { return int((c >> 8 & 15) + (c >> 4 & 15) + (c & 15)); };
    int light = 0, full = 0;
    for (int k = 16; k < 256 && !full; k++)
        if (const unsigned m = w(ram, kPalettes + 16 * k + 12); m && m < 0x2000)
            for (int i = 1; i < 16; i++) light += bright(now[16 * k + i]), full += bright(shade(b, m, i));
    if (!full) return false;
    light = std::min(256, 256 * light / full);
    for (int i = 0; i < 16; i++) {
        const unsigned c = shade(b, row.colours, i), d = light < 250 ? 0 : c & 0xf000;
        rgb[i] = b.video.Colour(uint16_t(d | (c >> 8 & 15) * light / 256 << 8 | (c >> 4 & 15) * light / 256 << 4 |
                            (c & 15) * light / 256)) |
            0xff000000u;
    }
    return true;
}

// The step of the list now shown
inline uint64_t step() { return preclip::newestStep; }

// A pose: groups of columns, each group x, y, columns, rows and its cells {attribute, tile}
inline void columns(const NeoGeo &b, Set &set, const Row &row, int x, int y, int slot) {
    uint32_t a = row.pose;
    const int groups = b.program[a];
    a += 2;
    for (int g = 0; g < groups; g++) {
        const int dx = int16_t(p(b, a)), dy = int16_t(p(b, a + 2)), cols = b.program[a + 4], high = b.program[a + 5];
        a += 6;
        for (int c = 0; c < cols && set.n < kCols; c++) {
            auto &q = set.c[set.n++];
            q.x = int16_t(row.turned ? x - dx - 16 * c - 16 : x + dx + 16 * c);
            q.y = int16_t((dy - y) & 511);
            q.h = uint8_t(high);
            for (int r = 0; r < high; r++, a += 4)
                q.attrs[r] = uint16_t(slot << 8 | ((p(b, a) & 0xff) ^ row.turned)), q.tiles[r] = uint16_t(p(b, a + 2));
            q.attr = q.attrs[0];
        }
    }
}

constexpr uint32_t layers[] = {0x10d38e, 0x10b1d6};

// clang-format off
constexpr Row rows[] = {
    // Mission 1, part 0: boat
    {0, 75, 178, 0x0, 0x0, 0, false},
    {0, 76, 178, 0x0, 0x0, 0, false},
    {2099, 2517, 107, 0x5c0e7e, 0xe54, 0, false},
    {2099, 2517, 107, 0x5c1552, 0xe55, 0, false},
    {2099, 2517, 107, 0x5c2492, 0xe56, 0, false},
    // Mission 1, part 1: slab
    {431, 792, 232, 0x5c290e, 0xe51, 0, false},
    // Mission 1, part 2: bones
    {420, 771, 64, 0x50780c, 0xc4e, 1, true},
    {544, 879, 64, 0x50780c, 0xc4e, 1, false},
    // Mission 1, part 3: bones
    {719, 456, 306, 0x0, 0x0, 1, false},
    {719, 512, 310, 0x0, 0x0, 1, false},
    {719, 555, 315, 0x0, 0x0, 1, false},
    {906, 249, 310, 0x0, 0x0, 1, false},
    {906, 279, 311, 0x0, 0x0, 1, false},
    {906, 316, 312, 0x0, 0x0, 1, false},
    {906, 333, 310, 0x0, 0x0, 1, false},
    {1070, 146, 299, 0x0, 0x0, 1, false},
    {1070, 180, 310, 0x0, 0x0, 1, false},
    // Mission 1, part 4: lava
    {70, 384, 208, 0x5c2aba, 0xe58, 0, false},
    {230, 512, 208, 0x5c2aba, 0xe58, 0, false},
    {636, 768, 208, 0x5c2aba, 0xe58, 0, false},
    {636, 896, 208, 0x5c2aba, 0xe58, 0, false},
    // Mission 1, part 9: bones, lava
    {0, 76, 64, 0x0, 0x0, 1, false},
    {0, 214, 64, 0x0, 0x0, 1, false},
    {657, 640, 240, 0x5c2a72, 0xe57, 0, false},
    {657, 896, 240, 0x5c2a72, 0xe57, 0, false},
    // Mission 2, part 1: bridge
    {208, 552, 168, 0x5c3d86, 0xe5f, 0, false},
    {208, 584, 168, 0x5c3dd2, 0xe5f, 0, false},
    {208, 616, 168, 0x0, 0x0, 0, false},
    {208, 648, 168, 0x0, 0x0, 0, false},
    {208, 680, 168, 0x0, 0x0, 0, false},
    {208, 712, 168, 0x0, 0x0, 0, false},
    {208, 744, 168, 0x0, 0x0, 0, false},
    {208, 776, 168, 0x0, 0x0, 0, false},
    {208, 808, 168, 0x0, 0x0, 0, false},
    {810, 1160, 136, 0x5c3d86, 0xe5f, 0, false},
    {810, 1192, 136, 0x5c3dd2, 0xe5f, 0, false},
    {810, 1224, 136, 0x0, 0x0, 0, false},
    {810, 1256, 136, 0x0, 0x0, 0, false},
    {810, 1288, 136, 0x0, 0x0, 0, false},
    {810, 1320, 136, 0x0, 0x0, 0, false},
    {810, 1352, 136, 0x0, 0x0, 0, false},
    {810, 1384, 136, 0x0, 0x0, 0, false},
    {810, 1416, 136, 0x0, 0x0, 0, false},
    {1648, 2144, 96, 0x0, 0x0, 0, false},
    {1648, 2176, 96, 0x0, 0x0, 0, false},
    {1648, 2208, 96, 0x0, 0x0, 0, false},
    {1977, 2304, 96, 0x5c3d86, 0xe5f, 0, false},
    {1977, 2336, 96, 0x5c3dd2, 0xe5f, 0, false},
    {1977, 2368, 96, 0x0, 0x0, 0, false},
    {1977, 2400, 96, 0x0, 0x0, 0, false},
    {1977, 2432, 96, 0x0, 0x0, 0, false},
    {1977, 2464, 96, 0x0, 0x0, 0, false},
    {1977, 2496, 96, 0x0, 0x0, 0, false},
    {1977, 2528, 96, 0x0, 0x0, 0, false},
    {1977, 2560, 96, 0x0, 0x0, 0, false},
    {1977, 2592, 96, 0x0, 0x0, 0, false},
    {2297, 2624, 96, 0x5c3dd2, 0xe5f, 0, false},
    {2297, 2656, 96, 0x5c3dd2, 0xe5f, 0, false},
    {2297, 2688, 96, 0x0, 0x0, 0, false},
    {2297, 2720, 96, 0x0, 0x0, 0, false},
    {2297, 2752, 96, 0x0, 0x0, 0, false},
    {2297, 2784, 96, 0x0, 0x0, 0, false},
    {2297, 2816, 96, 0x0, 0x0, 0, false},
    {2297, 2848, 96, 0x0, 0x0, 0, false},
    // Mission 2, part 3: wreck
    {1104, 1086, 56, 0x53c3a0, 0xc2c, 1, true},
    {1104, 1146, 56, 0x0, 0x0, 1, false},
    {1104, 1206, 56, 0x0, 0x0, 1, false},
    {3115, 1358, 432, 0x53c3a0, 0xc2c, 1, false},
    // Mission 2, part 4: lamp
    {0, 40, 192, 0x0, 0x0, 0, false},
    {0, 200, 192, 0x0, 0x0, 0, false},
    {0, 360, 192, 0x0, 0x0, 0, false},
    {0, 521, 192, 0x0, 0x0, 0, false},
    {290, 681, 192, 0x0, 0x0, 0, false},
    // Mission 3, part 1: column, gate
    {1184, 1582, 160, 0x5be3c0, 0xe2a, 0, false},
    {1750, 2128, 32, 0x0, 0x0, 0, false},
    // Mission 3, part 3: lift
    {0, 368, 136, 0x0, 0x0, 0, false},
    {304, 368, 136, 0x5be460, 0xe25, 0, true},
    {422, 782, 32, 0x5bdef0, 0xe25, 0, false},
    {703, 368, 360, 0x5be460, 0xe25, 0, true},
    // Mission 3, part 4: gondola
    {0, 376, 131, 0x0, 0x0, 0, false},
    {0, 430, 131, 0x0, 0x0, 0, false},
    {0, 490, 131, 0x0, 0x0, 0, false},
    {0, 534, -46, 0x0, 0x0, 0, false},
    {0, 534, 210, 0x0, 0x0, 0, false},
    {0, 588, -45, 0x0, 0x0, 0, false},
    {0, 648, -46, 0x0, 0x0, 0, false},
    {0, 648, 210, 0x0, 0x0, 0, false},
    {210, 216, 355, 0x0, 0x0, 0, false},
    {210, 270, 355, 0x5bd484, 0xe22, 0, false},
    {210, 330, 355, 0x5bd438, 0xe21, 0, false},
    {440, 376, 355, 0x0, 0x0, 0, false},
    {440, 430, 355, 0x0, 0x0, 0, false},
    {440, 490, 355, 0x0, 0x0, 0, false},
    {608, 58, 36, 0x0, 0x0, 0, false},
    {608, 112, 36, 0x5bd484, 0xe22, 0, false},
    {608, 172, 36, 0x5bd438, 0xe21, 0, false},
    {785, 216, 36, 0x5bd438, 0xe21, 0, false},
    {785, 270, 36, 0x5bd484, 0xe22, 0, false},
    {785, 330, 36, 0x5bd438, 0xe21, 0, false},
    {1232, 376, 481, 0x5bd438, 0xe21, 0, false},
    {1232, 430, 481, 0x5bd484, 0xe22, 0, false},
    {1232, 430, 767, 0x5bd484, 0xe22, 0, false},
    {1232, 490, 481, 0x0, 0x0, 0, false},
    {1400, 112, 767, 0x5bd484, 0xe22, 0, false},
    {1400, 181, 737, 0x0, 0x0, 0, false},
    {1400, 534, 481, 0x5bd438, 0xe21, 0, false},
    {1400, 588, 481, 0x5bd484, 0xe22, 0, false},
    {1400, 648, 481, 0x0, 0x0, 0, false},
    {1856, 58, 767, 0x0, 0x0, 0, false},
    {1856, 112, 767, 0x0, 0x0, 0, false},
    {1856, 172, 767, 0x0, 0x0, 0, false},
    {1856, 216, 882, 0x0, 0x0, 0, false},
    {1856, 270, 882, 0x5bd484, 0xe22, 0, false},
    {1856, 330, 882, 0x5bd438, 0xe21, 0, false},
    {2192, 214, 767, 0x0, 0x0, 0, false},
    {2192, 268, 767, 0x0, 0x0, 0, false},
    {2192, 328, 767, 0x0, 0x0, 0, false},
    // Mission 3, part 5: post
    {0, 77, 74, 0x0, 0x0, 0, false},
    {855, 1256, 74, 0x5bdb34, 0xe24, 0, false},
    {1210, 1577, 74, 0x5bdb34, 0xe24, 0, false},
    {1520, 1896, 74, 0x5bdb34, 0xe24, 0, false},
    // Mission 4, part 0: harbour crane
    {0, 64, 224, 0x0, 0x0, 0, false},
    {0, 352, 224, 0x0, 0x0, 0, false},
    {310, 640, 224, 0x5c0814, 0xe4c, 0, false},
    {616, 928, 224, 0x5c0814, 0xe4c, 0, false},
    {1339, 1520, 240, 0x5c0814, 0xe4c, 0, false},
    {1400, 1776, 240, 0x0, 0x0, 0, false},
    {1661, 2096, 240, 0x0, 0x0, 0, false},
    // Mission 4, part 1: machine
    {2718, 3067, 7, 0x5beb64, 0xe48, 0, false},
    {2718, 3067, 7, 0x5bf754, 0xe48, 0, false},
    // Mission 5, part 5: bones
    {0, 68, 69, 0x0, 0x0, 1, false},
    {0, 211, 72, 0x0, 0x0, 1, false},
    {0, 263, 69, 0x0, 0x0, 1, false},
    {0, 358, 73, 0x0, 0x0, 1, false},
    {0, 384, 73, 0x0, 0x0, 1, false},
    {0, 408, 70, 0x0, 0x0, 1, false},
};

constexpr Area areas[] = { // mission, part (from 0), first row, rows
    {0, 0, 0, 5},
    {0, 1, 5, 1},
    {0, 2, 6, 2},
    {0, 3, 8, 9},
    {0, 4, 17, 4},
    {0, 9, 21, 4},
    {1, 1, 25, 39},
    {1, 3, 64, 4},
    {1, 4, 68, 5},
    {2, 1, 73, 2},
    {2, 3, 75, 4},
    {2, 4, 79, 38},
    {2, 5, 117, 4},
    {3, 0, 121, 7},
    {3, 1, 128, 2},
    {4, 5, 130, 6},
    {4, 8, 130, 6},
};
// clang-format on
} // namespace stands
