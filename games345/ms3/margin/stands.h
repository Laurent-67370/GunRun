// Metal Slug 3's inert scenery (margin/stands.inc). Rows made from the cartridge's lists and checked by a program.
namespace stands {
constexpr uint32_t kCamera = 0xe362, kColours = 0x5d6e;

// Mission 2's ice cave runs to the left first: the bones lie on its way back to the right
inline bool wayBack(const uint8_t *ram, uint16_t colours) { return colours != 0x9f9 || w(ram, kCamera) >= 1921; }

// (from 0xff00 on: a fixed place; 9F9, the big bones, is 9FA where there is blood)
inline bool coloured(const uint8_t *ram, int slot, uint16_t colours) {
    if (!wayBack(ram, colours)) return false;
    if (colours >= 0xff00) return slot == (colours & 0xff);
    return w(ram, kColours + 16 * slot + 10) == unsigned(colours + (colours == 0x9f9 && !ram[0xfd92]));
}

// The same from the cartridge (five bits each, no black fade on), as the game puts them down
inline bool colours(const NeoGeo &b, const Row &row, uint32_t *rgb) {
    const uint8_t *ram = b.ram.data();
    if (!wayBack(ram, row.colours) || row.colours >= 0xff00 || ram[0x8d9e] || ram[0x8da0] || ram[0x8da2]) return false;
    const uint8_t *from = &b.program[0x100000 + 32 * (row.colours + (row.colours == 0x9f9 && !ram[0xfd92]))];
    for (int i = 1; i < 16; i++) {
        const int c = from[2 * i] << 8 | from[2 * i + 1], red = c >> 10 & 31, green = c >> 5 & 31, blue = c & 31;
        rgb[i] = b.video.Colour(uint16_t((red & 1) << 14 | (green & 1) << 13 | (blue & 1) << 12 | red >> 1 << 8 |
                     green >> 1 << 4 | blue >> 1)) |
            0xff000000u;
    }
    return true;
}

// The step of the list now shown
inline uint64_t step() { return preclip::shown; }

// A pose: groups of columns, each group x, y, columns, rows and its tiles; all of one palette
inline void columns(const NeoGeo &b, Set &set, const Row &row, int x, int y, int slot) {
    const auto p = [&](uint32_t a) { return unsigned(b.program[a] << 8 | b.program[a + 1]); };
    uint32_t a = row.pose;
    const int groups = p(a) >> 8, more = (p(a) & 0xff) ^ row.turned;
    a += 2;
    for (int g = 0; g < groups; g++) {
        const int dx = int16_t(p(a)), dy = int16_t(p(a + 2)), cols = p(a + 4) >> 8, high = p(a + 4) & 0xff;
        a += 6;
        for (int c = 0; c < cols && set.n < kCols; c++) {
            auto &q = set.c[set.n++];
            q.x = int16_t(row.turned ? x - dx - 16 * c - 16 : x + dx + 16 * c);
            q.y = int16_t((-y - dy) & 511);
            q.h = uint8_t(high);
            q.attr = uint16_t(slot << 8 | more);
            for (int r = 0; r < high; r++, a += 2) q.tiles[r] = uint16_t(p(a));
        }
    }
}

constexpr uint32_t layers[] = {0x10e2d8, 0x10c120};

// clang-format off
constexpr Row rows[] = {
    // Mission 1, part 0: fish, hatch in the road, hut, sign, wooden pier
    {0, 376, 120, 0x48e9ac, 0x411, 0, false},
    {128, 512, 96, 0x48e9bc, 0x411, 0, false},
    {128, 512, 96, 0x48e9d8, 0x411, 0, false},
    {272, 656, 64, 0x48ea00, 0x411, 0, false},
    {1184, 1454, 207, 0x0, 0x0, 1, false},
    {1304, 1672, 216, 0x5a1868, 0x5b7, 0, false},
    {2464, 2816, 149, 0x5a18f0, 0x5b7, 0, false},
    {2464, 2912, 176, 0x5a17be, 0x5b7, 0, false},
    {2696, 3104, 232, 0x0, 0x0, 1, false},
    {3136, 3568, 0, 0x48ed2c, 0x440, 1, false},
    {3776, 4207, 0, 0x48ed2c, 0x440, 1, false},
    // Mission 1, part 1: rock under water
    {0, 96, 2048, 0x48f616, 0xff11, 0, false},
    {256, 232, 1664, 0x48f466, 0xff11, 0, false},
    {408, 96, 1536, 0x48f616, 0xff11, 0, false},
    {1304, 224, 640, 0x48f466, 0xff11, 0, false},
    {1448, 96, 512, 0x48f616, 0xff11, 0, false},
    {1536, 224, 384, 0x48f466, 0xff11, 0, false},
    {3696, 736, 1280, 0x48f616, 0xff11, 0, false},
    // Mission 1, part 3: crates
    {392, 744, 64, 0x4894c4, 0x575, 1, false},
    {436, 784, 64, 0x4894c4, 0x575, 1, false},
    {552, 904, 64, 0x4894c4, 0x575, 1, false},
    {592, 944, 64, 0x4894f2, 0x575, 1, false},
    {696, 1048, 64, 0x4894f2, 0x575, 1, false},
    {736, 1088, 64, 0x4894c4, 0x575, 1, false},
    {896, 1248, 64, 0x4894c4, 0x575, 1, false},
    {936, 1288, 64, 0x4894f2, 0x575, 1, false},
    {976, 1328, 64, 0x4894c4, 0x575, 1, false},
    {1016, 1368, 64, 0x4894f2, 0x575, 1, false},
    {1056, 1408, 64, 0x4894c4, 0x575, 1, false},
    // Mission 2, part 0: arrow
    {2616, 2968, 248, 0x5a199a, 0x11d, 0, false},
    // Mission 2, part 1: hut
    {944, 280, 1216, 0x0, 0x0, 0, false},
    // Mission 2, part 3: arrow, plants, ice, rocks, smoke
    {0, 2120, 40, 0x5a199a, 0x11d, 0, true},
    {1672, 0, 0, 0x0, 0x0, 0, false},
    {1960, 416, 36, 0x2b10aa, 0x9f9, 0, false},
    {2088, 544, 162, 0x2b10e2, 0x9f9, 0, false},
    {2272, 728, 36, 0x2b1128, 0x9f9, 0, false},
    {2356, 812, 36, 0x2b1152, 0x9f9, 0, false},
    {2408, 864, 162, 0x2b10fc, 0x9f9, 0, false},
    // Mission 3, part 6: cloud
    {224, 639, 188, 0x50dabc, 0x48e, 0, false},
    {304, 719, 160, 0x50da92, 0x48e, 0, false},
    {584, 1000, 188, 0x50dabc, 0x48e, 0, false},
    {704, 1119, 160, 0x50da92, 0x48e, 0, false},
    {912, 1328, 188, 0x50dabc, 0x48e, 0, false},
    {976, 1391, 216, 0x50da6a, 0x48e, 0, false},
    {1616, 2031, 272, 0x50d9a2, 0x48e, 0, false},
    {1704, 2119, 216, 0x50da92, 0x48e, 0, false},
    {1736, 2151, 272, 0x50da6a, 0x48e, 0, false},
    {1888, 2303, 240, 0x50dabc, 0x48e, 0, false},
    {1936, 2351, 216, 0x50da92, 0x48e, 0, false},
    {1976, 2391, 272, 0x50da6a, 0x48e, 0, false},
    {2456, 2871, 272, 0x50da6a, 0x48e, 0, false},
    {2504, 2919, 216, 0x50da92, 0x48e, 0, false},
    {2560, 2975, 248, 0x50dabc, 0x48e, 0, false},
    {2656, 3072, 272, 0x50da6a, 0x48e, 0, false},
    {2872, 3287, 216, 0x50da92, 0x48e, 0, false},
    {2928, 3344, 272, 0x50d9a2, 0x48e, 0, false},
    {3248, 3664, 248, 0x50dabc, 0x48e, 0, false},
    {3336, 3752, 272, 0x50da6a, 0x48e, 0, false},
    {3400, 3816, 272, 0x50d9a2, 0x48e, 0, false},
    {3488, 3903, 232, 0x50dabc, 0x48e, 0, false},
    // Mission 4, part 0: plants, ice, rocks
    {0, 24, 56, 0x2a2714, 0x9f7, 0, false},
    {0, 136, 68, 0x2a272c, 0x9f7, 0, false},
    {0, 168, 72, 0x2a2744, 0x9f8, 0, false},
    {0, 392, 96, 0x2a2744, 0x9f8, 0, false},
    {80, 424, 88, 0x2a275c, 0x9f8, 0, false},
    {128, 448, 80, 0x2a2750, 0x9f8, 0, false},
    {224, 600, 80, 0x2a275c, 0x9f8, 0, false},
    {224, 616, 72, 0x2a2744, 0x9f8, 0, false},
    {2048, 2438, 94, 0x3a7728, 0x93b, 0, true},
    {2112, 2494, 77, 0x3a775c, 0x93b, 0, false},
    {2112, 2504, 56, 0x3a7784, 0x93b, 0, false},
    {2176, 2536, 48, 0x3a77ea, 0x93b, 0, false},
    {2176, 2560, 64, 0x3a776c, 0xa6c, 0, false},
    {2176, 2592, 58, 0x3a773c, 0x93b, 0, false},
    {2264, 2616, 48, 0x3a77c2, 0xa6b, 0, true},
    {2264, 2632, 48, 0x3a77d4, 0xa6b, 0, false},
    {2264, 2640, 64, 0x3a7784, 0xa6c, 0, false},
    {2264, 2664, 56, 0x3a775c, 0x93b, 0, false},
    {2264, 2688, 40, 0x3a773c, 0xa6b, 0, false},
    {2400, 2728, 58, 0x3a77c2, 0xa6c, 0, true},
    {2400, 2733, 24, 0x3a779c, 0xa6b, 0, false},
    {2448, 2800, 50, 0x3a7910, 0x93b, 0, false},
    {2448, 2824, 40, 0x3a7828, 0x93b, 0, false},
    {2448, 2856, 32, 0x3a780a, 0xa6b, 0, true},
    {2544, 2896, 50, 0x3a78e4, 0x93b, 0, true},
    {2592, 2944, 32, 0x3a7870, 0xa6b, 0, false},
    {2648, 3000, 32, 0x3a78a2, 0xa6b, 0, false},
    {2664, 3016, 48, 0x3a77f6, 0xa6b, 0, false},
    {2688, 3040, 16, 0x3a7910, 0xa6b, 0, false},
    {2704, 3056, 44, 0x3a7890, 0xa6b, 0, true},
    {2726, 3078, 30, 0x3a78b6, 0xa6b, 0, true},
    {2744, 3112, 120, 0x3a773c, 0xa6b, 0, true},
    {2768, 3116, 40, 0x3a7870, 0xa6b, 0, false},
    {2768, 3128, 0, 0x3a7910, 0xa6b, 0, false},
    {2768, 3136, 118, 0x3a773c, 0xa6b, 0, true},
    {2768, 3144, 24, 0x3a78e4, 0xa6b, 0, false},
    {2768, 3152, 40, 0x3a780a, 0xa6b, 0, false},
    {2800, 3152, 120, 0x3a7828, 0xa6c, 0, true},
    // Mission 4, part 1: hut, plants, ice, rocks, sign
    {0, 248, 166, 0x5a168c, 0x5b7, 0, false},
    {0, 328, 246, 0x5a17be, 0x5b7, 0, false},
    {192, 552, 289, 0x3c89ee, 0x21a, 0, true},
    {312, 672, 330, 0x3c8f76, 0x21a, 0, false},
    {496, 848, 289, 0x3c9078, 0x21a, 0, true},
    {520, 920, 366, 0x5a1714, 0x5b7, 0, false},
    {616, 968, 409, 0x3c8c68, 0x21a, 0, false},
    {616, 1008, 329, 0x3c8ace, 0x21a, 0, false},
    {720, 1112, 446, 0x5a1538, 0x5b7, 0, false},
    {728, 1080, 449, 0x3c8f76, 0x21a, 0, false},
    {1048, 765, 688, 0x3c8d46, 0x21a, 0, false},
    {1072, 776, 686, 0x5a17be, 0x5b7, 0, false},
    {1192, 1008, 769, 0x3c9078, 0x21a, 0, false},
    {1792, 1552, 801, 0x3c8ace, 0x21a, 0, false},
    {1864, 1624, 801, 0x3c8f76, 0x21a, 0, false},
    {1976, 1736, 817, 0x3c9078, 0x21a, 0, true},
    {2128, 1906, 848, 0x0, 0x0, 1, false},
    // Mission 4, part 4: hut
    {360, 786, 64, 0x0, 0x0, 1, false},
    {1272, 1688, 128, 0x0, 0x0, 1, false},
    // Mission 4, part 11: hut, sign
    {0, 56, 40, 0x0, 0x0, 0, false},
    {0, 312, 40, 0x5a14b0, 0x5b7, 0, false},
    {0, 696, 40, 0x5a14b0, 0x5b7, 0, false},
    {0, 880, 40, 0x5a1868, 0x5b7, 0, false},
    {0, 1264, 40, 0x5a1868, 0x5b7, 0, false},
    {0, 1544, 40, 0x0, 0x0, 0, false},
    // Mission 4, part 13: mummy sign
    {0, 16, 23, 0x0, 0x0, 0, false},
    // Mission 5, part 8: the dead. The list has eight poses for each place: only kept, not drawn ahead
    {912, 1264, 52, 0x0, 0x0, 0, false},
    {1672, 2024, 32, 0x0, 0x0, 0, false},
    {1672, 2024, 52, 0x0, 0x0, 0, false},
    {2712, 3064, 84, 0x0, 0x0, 0, false},
    {2712, 3064, 104, 0x0, 0x0, 0, false},
    {3280, 3632, 196, 0x0, 0x0, 0, false},
    {3280, 3632, 200, 0x0, 0x0, 0, false},
    // Mission 5, part 10: plants, ice, rocks
    {0, 160, 48, 0x3c89ee, 0x33a, 0, true},
    {0, 232, 48, 0x3c8ace, 0x33a, 0, true},
    {0, 328, 48, 0x3c9d9e, 0x33a, 0, true},
    {16, 368, 48, 0x3c9d9e, 0x33a, 0, true},
    {80, 432, 48, 0x3c8c68, 0x33a, 0, false},
    {104, 456, 48, 0x3c8d46, 0x33a, 0, true},
    {176, 528, 48, 0x3c89ee, 0x33a, 0, false},
    {216, 568, 48, 0x3c9d9e, 0x33a, 0, true},
    {288, 640, 48, 0x3c9d9e, 0x33a, 0, true},
    {352, 704, 48, 0x3c9730, 0x33a, 0, false},
    {376, 728, 48, 0x3c89ee, 0x33a, 0, false},
};

constexpr Area areas[] = { // mission, part (from 0), first row, rows
    {0, 0, 0, 11},
    {0, 1, 11, 7},
    {0, 3, 18, 11},
    {0, 5, 4, 7},
    {0, 6, 11, 7},
    {1, 0, 29, 1},
    {1, 1, 30, 1},
    {1, 2, 29, 1},
    {1, 3, 31, 7},
    {1, 4, 29, 1},
    {1, 5, 31, 7},
    {1, 6, 29, 1},
    {1, 7, 29, 1},
    {2, 6, 38, 22},
    {3, 0, 60, 38},
    {3, 1, 98, 17},
    {3, 4, 115, 2},
    {3, 11, 117, 6},
    {3, 13, 123, 1},
    {4, 8, 124, 7},
    {4, 10, 131, 11},
};
// clang-format on
} // namespace stands
