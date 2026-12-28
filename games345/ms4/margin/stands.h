// Metal Slug 4's inert scenery (margin/stands.inc). Rows made from the cartridge's lists and checked by a program.
namespace stands {
constexpr uint32_t kCamera = 0xed16, kPalettes = 0x79d6;

inline bool coloured(const uint8_t *ram, int slot, uint16_t colours) {
    return w(ram, kPalettes + 16 * slot) == colours;
}

inline unsigned p(const NeoGeo &b, uint32_t a) { return unsigned(b.program[a] << 8 | b.program[a + 1]); }

// Colour i of palette n in the cartridge
inline uint16_t shade(const NeoGeo &b, unsigned n, int i) {
    return uint16_t(p(b, 0x227ba4 + int16_t(uint16_t(2 * p(b, 0x200004 + 32 * n + 2 * i)))));
}

// A row's colours from the cartridge, as dark as the scene is: the game takes the same off every colour
inline bool colours(const NeoGeo &b, const Row &row, uint32_t *rgb) {
    const uint8_t *ram = b.ram.data();
    const uint16_t *now = b.video.s.palette[b.video.s.paletteBank];
    int off = 16;
    for (int k = 16; k < 256; k++) {
        const unsigned m = w(ram, kPalettes + 16 * k);
        if (!m || m >= 0x2000) continue;
        int most = 0, less = 0;
        for (int i = 1; i < 16; i++)
            for (int s : {0, 4, 8}) {
                const int full = shade(b, m, i) >> s & 15;
                most = std::max(most, full), less = std::max(less, full - (now[16 * k + i] >> s & 15));
            }
        if (most >= 12) off = std::min(off, less);
    }
    if (off == 16) return false;
    for (int i = 0; i < 16; i++) {
        const uint16_t c = shade(b, row.colours, i);
        uint16_t dark = off ? 0 : c & 0xf000;
        for (int s : {0, 4, 8}) dark = uint16_t(dark | std::max(0, (c >> s & 15) - off) << s);
        rgb[i] = b.video.Colour(dark) | 0xff000000u;
    }
    return true;
}

// The step of the list now shown
inline uint64_t step() { return preclip::newestStep; }

// A pose: groups of columns, each group x, y, columns, rows and its tiles; all of one palette
inline void columns(const NeoGeo &b, Set &set, const Row &row, int x, int y, int slot) {
    uint32_t a = row.pose;
    const int groups = b.program[a], more = b.program[a + 1] ^ row.turned;
    a += 2;
    for (int g = 0; g < groups; g++) {
        const int dx = int16_t(p(b, a)), dy = int16_t(p(b, a + 2)), cols = b.program[a + 4], high = b.program[a + 5];
        a += 6;
        for (int c = 0; c < cols && set.n < kCols; c++) {
            auto &q = set.c[set.n++];
            q.x = int16_t(row.turned ? x - dx - 16 * c - 16 : x + dx + 16 * c);
            q.y = int16_t((-y - dy) & 511);
            q.h = uint8_t(high);
            q.attr = uint16_t(slot << 8 | more);
            for (int r = 0; r < high; r++, a += 2) q.tiles[r] = uint16_t(p(b, a));
        }
    }
}

constexpr uint32_t layers[] = {0x10ec8c, 0x10cad4};

// clang-format off
constexpr Row rows[] = {
    // Mission 3, part 0: pointing mark
    {30, 371, 288, 0x405124, 0x11d, 0, false},
    {570, 868, 48, 0x404d9e, 0x11d, 0, false},
    // Mission 3, part 2: pointing mark
    {0, 307, 176, 0x0, 0x0, 0, false},
    {144, 306, 432, 0x0, 0x0, 0, false},
    {288, 60, 616, 0x0, 0x0, 0, false},
    {512, 290, 798, 0x0, 0x0, 0, false},
    {710, 294, 946, 0x0, 0x0, 0, false},
    {800, 304, 1126, 0x0, 0x0, 0, false},
    // Mission 3, part 4: container, containers
    {0, 257, 48, 0x0, 0x0, 1, false},
    {0, 302, 48, 0x0, 0x0, 1, false},
    {30, 392, 48, 0x403690, 0x575, 1, false},
    {70, 432, 48, 0x403768, 0x575, 1, false},
    {70, 477, 48, 0x403768, 0x575, 1, false},
    {160, 523, 48, 0x403768, 0x575, 1, false},
    {160, 568, 48, 0x403768, 0x575, 1, false},
    {390, 752, 48, 0x403796, 0x575, 1, false},
    {390, 797, 48, 0x403796, 0x575, 1, false},
    {480, 842, 48, 0x403796, 0x575, 1, false},
    {480, 887, 48, 0x403768, 0x575, 1, false},
    // Mission 3, part 5: snowy logs
    {1961, 2366, 542, 0x34a9a4, 0xcc5, 1, false},
    // Mission 4, part 0: arrow sign, barrels and rubble in front, haunted house front
    {0, 272, -16, 0x0, 0x0, 0, false},
    {1035, 1368, 91, 0x404bc2, 0x5b7, 0, false},
    {1158, 1511, 78, 0x404c6c, 0x5b7, 0, false},
    {1440, 1776, 0, 0x38b5c4, 0xd07, 0, false},
    // Mission 4, part 1: thing in front
    {1245, 1611, 216, 0x38b64c, 0xd02, 0, false},
    // Mission 4, part 2: arch left, arch right
    {0, 0, 32, 0x0, 0x0, 0, false},
    {0, 316, 32, 0x0, 0x0, 0, false},
    {32, 346, 32, 0x38b9b2, 0xd09, 0, false},
    // Mission 4, part 4: carved gate
    {0, 128, -1, 0x0, 0x0, 0, false},
    // Mission 5, part 0: container, containers
    {110, 456, 40, 0x403768, 0x575, 1, false},
    {890, 1221, 40, 0x403690, 0x575, 1, false},
    {890, 1266, 40, 0x403768, 0x575, 1, false},
    {950, 1316, 40, 0x403796, 0x575, 1, false},
    {1055, 1421, 40, 0x403796, 0x575, 1, false},
    {1055, 1476, 40, 0x0, 0x0, 1, false},
    {1175, 1516, 40, 0x403690, 0x575, 1, false},
    {1692, 2060, 40, 0x403768, 0x575, 1, false},
    {1860, 2226, 40, 0x403768, 0x575, 1, false},
    {1860, 2271, 40, 0x0, 0x0, 1, false},
    // Mission 5, part 1: hanging platform
    {0, 160, 184, 0x0, 0x0, 0, false},
    // Mission 5, part 3: hanging platform
    {1024, 1384, 232, 0x38b9d2, 0xd0e, 0, false},
    {1110, 1384, 232, 0x0, 0x0, 0, false},
    // Mission 5, part 4: hanging platform
    {0, 128, 128, 0x0, 0x0, 0, false},
    // Mission 6, part 0: shaft front
    {0, 128, 0, 0x0, 0x0, 0, false},
    // Mission 6, part 1: shaft front
    {80, 0, 1592, 0x0, 0x0, 0, false},
    {80, 352, 1584, 0x0, 0x0, 0, false},
    {191, 0, 1488, 0x0, 0x0, 0, false},
    {381, 0, 1304, 0x0, 0x0, 0, false},
    {381, 352, 1304, 0x0, 0x0, 0, false},
    {466, 0, 1208, 0x0, 0x0, 0, false},
    {466, 352, 1200, 0x0, 0x0, 0, false},
    {670, 352, 1008, 0x0, 0x0, 0, false},
    {855, 0, 824, 0x0, 0x0, 0, false},
    {949, 0, 720, 0x0, 0x0, 0, false},
    {1033, 352, 632, 0x0, 0x0, 0, false},
    {1140, 0, 528, 0x0, 0x0, 0, false},
    {1140, 352, 528, 0x0, 0x0, 0, false},
    {1327, 0, 344, 0x0, 0x0, 0, false},
    {1327, 352, 344, 0x0, 0x0, 0, false},
    {1429, 0, 240, 0x0, 0x0, 0, false},
    {1429, 352, 240, 0x0, 0x0, 0, false},
    {1650, 0, 0, 0x0, 0x0, 0, false},
    {1650, 320, 0, 0x0, 0x0, 0, false},
    // Mission 6, part 3: containers
    {0, 236, 48, 0x0, 0x0, 1, false},
    {0, 279, 48, 0x0, 0x0, 1, false},
    {0, 326, 48, 0x0, 0x0, 1, false},
    {50, 406, 48, 0x403796, 0x575, 1, false},
    {50, 451, 48, 0x403796, 0x575, 1, false},
    // Mission 6, part 9: shaft front
    {417, 776, 0, 0x38c410, 0xd19, 0, false},
    // Mission 6, part 10: shaft front
    {0, 64, 32, 0x0, 0x0, 0, false},
};

constexpr Area areas[] = { // mission, part (from 0), first row, rows
    {2, 0, 0, 2},
    {2, 2, 2, 6},
    {2, 4, 8, 11},
    {2, 5, 19, 1},
    {3, 0, 20, 4},
    {3, 1, 24, 1},
    {3, 2, 25, 3},
    {3, 4, 28, 1},
    {4, 0, 29, 10},
    {4, 1, 39, 1},
    {4, 3, 40, 2},
    {4, 4, 42, 1},
    {5, 0, 43, 1},
    {5, 1, 44, 19},
    {5, 3, 63, 5},
    {5, 9, 68, 1},
    {5, 10, 69, 1},
};
// clang-format on
} // namespace stands
