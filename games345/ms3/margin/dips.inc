// The board's settings from the launcher (MSLUG_DIPS="freeplay level lives continue time [showlevel]", as for Metal
// Slug 1, 2 and X). The BIOS copies the kept settings to 10FD84-10FD93 for the game, in the order of the cartridge's
// table (at 2C9C): +4 lives, +6 continues, +7 level, +8 time, +11 credit/level (3: both shown). They go there, over the
// battery RAM's, which is left alone. Free Play is the board's own switch 7. Without the variable, or before the BIOS
// has filled the place, nothing is touched.
#include <cstdio>

namespace dips {
struct Set {
    int free, level, lives, cont, time, show;
    bool on;
};

inline const Set &chosen() {
    static const Set s = [] {
        Set q{};
        const char *e = std::getenv("MSLUG_DIPS");
        q.on = e &&
            std::sscanf(e, "%1d %1d %1d %1d %2d %1d", &q.free, &q.level, &q.lives, &q.cont, &q.time, &q.show) >= 5 &&
            q.free >= 0 && q.free <= 1 && q.level >= 1 && q.level <= 8 && q.lives >= 1 && q.lives <= 9 && q.cont >= 0 &&
            q.cont <= 1 && q.time >= 60 && q.time <= 90 && q.time % 10 == 0;
        return q;
    }();
    return s;
}

// SLUG_DIPS_MORE="demo manual blood language" (dips.h of 1, 2 and X): a number, or - for the cartridge's own. The
// language counts from Japanese there, and is English, Portuguese, Spanish, Japanese in 3, 4 and 5's tables.
inline const int *more() {
    static const struct More {
        int v[4] = {-1, -1, -1, -1};

        More() {
            const char *e = std::getenv("SLUG_DIPS_MORE");
            char w[4][4];
            if (!e || std::sscanf(e, "%3s %3s %3s %3s", w[0], w[1], w[2], w[3]) != 4) return;
            for (int i = 0; i < 4; i++)
                if (w[i][0] >= '0' && w[i][0] <= (i == 3 ? '3' : '1') && !w[i][1]) v[i] = w[i][0] - '0';
            // "-" is On, On and English: written too, or a change in the test menu would count
            for (int i : {0, 1})
                if (v[i] < 0) v[i] = 1;
            v[3] = v[3] < 0 ? 0 : (v[3] + 3) % 4;
        }
    } s;

    return s.v;
}

template <class Board> inline void frame(Board &board) {
    const Set &set = chosen();
    if (!set.on) return;
    if (set.free) board.dips &= uint8_t(~0x40);
    uint8_t *p = board.ram.data() + 0xFD84;
    for (int i = 0; i < 4; i++)
        if (p[i] != 0xFF) return;
    if (p[4] < 1 || p[4] > 99 || p[5] != 0xFF || p[6] > 1 || p[7] > 7 || p[8] > 3) return;
    p[4] = uint8_t(set.lives);
    p[6] = uint8_t(set.cont);
    p[7] = uint8_t(set.level - 1);
    p[8] = uint8_t((set.time - 60) / 10);
    if (p[11] <= 3) p[11] = set.show == 1 ? 3 : 2; // 2: the cartridge's own
    static constexpr int kMore[4] = {9, 10, 14, 13};
    for (int i = 0; i < 4; i++)
        if (more()[i] >= 0 && p[kMore[i]] <= 3) p[kMore[i]] = uint8_t(more()[i]);
}
} // namespace dips
