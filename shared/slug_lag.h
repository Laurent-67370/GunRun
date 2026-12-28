// Less input lag, and what shows it: the rows all six games have, the same names, words, choices and behavior
// everywhere (the launcher: go.cpp; the menus: slug_lag12.cpp for 1, 2 and X, games345/features.cpp for 3, 4 and 5,
// whose engine has had the options themselves from the start), and the words of the readouts. The first choice is the
// usual one: off. X(key in settings.ini, tab, title, what it does, choices...); run_ahead's choices are kept by name
// (slug::kRunAheadIds).
#pragma once
#include "slug_either.h"
#include "slug_names.h"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#ifdef _WIN32
extern "C" __declspec(dllimport) int __stdcall QueryThreadCycleTime(void *, unsigned long long *);
extern "C" __declspec(dllimport) void *__stdcall GetCurrentThread(void);
#else
#include <time.h>
#endif
#define SLUG_LAG(X)                                                                                                    \
    X(run_ahead, "Controls", SLUG_AHEAD,                                                                               \
        "Cuts input lag (called run-ahead in other programs). The game takes a few frames to react to a button. This " \
        "works those frames out in advance, so you see the result sooner. The game itself plays exactly the same. It " \
        "needs a fast PC, even more so with 2 or more frames. Auto uses as many as your PC can handle, up to 3. If "   \
        "you pick a number and pictures come late, it turns itself down for a while.",                                 \
        "Off", "Auto", "1 frame", "2 frames", "3 frames", "4 frames")                                                  \
    X(early_frame, "Controls", SLUG_EARLY,                                                                             \
        "Cuts input lag by about 8 ms (also called early frame). The next frame starts the moment you press or let "   \
        "go of a button, instead of up to a "                                                                          \
        "frame later. The game's speed stays the same. It uses a bit more of your processor, and does nothing while "  \
        "Rapid "                                                                                                       \
        "fire is on.",                                                                                                 \
        "Off", "On")                                                                                                   \
    X(one_frame_less, "Controls", SLUG_SOONER,                                                                         \
        "Cuts input lag by 17 ms (also called one frame less). Each picture is shown one frame sooner than the "       \
        "arcade board showed it. The game itself plays exactly the same. It needs a fast PC, as much as 1 frame "      \
        "of " SLUG_AHEAD ", and it turns itself off for a while if pictures come late.",                               \
        "Off", "On")                                                                                                   \
    X(input_lag, "Display", "Input lag readout",                                                                       \
        "Shows the input lag at the bottom of the picture: the total, how many frames the game takes to react, how "   \
        "many the options under " SLUG_LESS_LAG                                                                        \
        " save, and how long this program takes. Your screen adds a little on top of that.",                           \
        "Off", "On")
#define SLUG_FPS_WORDS                                                                                                 \
    "Shows the frames per second in the top right corner. It should say 59, because the Neo Geo runs at 59.19 Hz. If " \
    "it's lower, your computer can't keep up. Game speed is the game's own: 100% is full speed, and it drops when "    \
    "the game slows down like it did in the arcade."
#define SLUG_FPS_CHOICES "Off", "On", "On, with game speed"

enum {

#define X(key, ...) SLUG_LAG_##key,
    SLUG_LAG(X)
#undef X
        SLUG_LAG_COUNT
};

namespace slug {
#define SLUG_RUN_AHEAD_IDS "off", "auto", "1", "2", "3", "4" // As games345/features.cpp's
#define SLUG_RUN_AHEAD_NUMBERS "off", "1", "2", "3", "4"
constexpr double kFrameMs = 1000 / 59.185606;

// checks: the work this thread has done, in ms: other programs' turns on a busy computer are not in it
inline double WorkMs() {
#ifdef _WIN32
    static const double each = [] {
        const auto from = std::chrono::steady_clock::now();
        const unsigned long long a = __builtin_ia32_rdtsc();
        while (std::chrono::steady_clock::now() - from < std::chrono::milliseconds(100)) {
        }
        const unsigned long long b = __builtin_ia32_rdtsc();
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count() /
            static_cast<double>(b - a);
    }();
    unsigned long long n = 0;
    QueryThreadCycleTime(GetCurrentThread(), &n);
    return static_cast<double>(n) * each;
#else
    timespec t;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return 1000.0 * static_cast<double>(t.tv_sec) + static_cast<double>(t.tv_nsec) / 1e6;
#endif
}

// A check's clock: SLUG_LAG_TIMES=file: ms of each frame, kept in memory and written as the program ends
struct Times {
    const char *file = std::getenv("SLUG_LAG_TIMES");
    std::vector<float> ms;

    Times() {
        if (file) ms.reserve(100000);
    }

    void Add(double one) {
        if (file) ms.push_back(static_cast<float>(one));
    }

    ~Times() {
        std::FILE *f = file ? std::fopen(file, "w") : nullptr;
        if (!f) return;
        for (float one : ms) std::fprintf(f, "%.3f\n", one);
        std::fclose(f);
    }
};

// A chosen number of frames ahead, and One frame less, on a computer that can't keep up: one frame fewer when 3 of the
// last 30 pictures were late, or as many as it takes to be in time, the run-ahead's first; said on screen once. One
// more again only after 10 seconds of pictures that would have been in time with it too, with room to spare; taken back
// within half a minute, the wait doubles (up to 2 minutes): it must not swing to and fro.
class Guard {
public:
    // What may run: a ceiling, not a count left out. How many frames can be hidden changes with the scene; the ceiling
    // rises only by the wait below
    int Ahead(int chosen) const { return std::min(chosen, m_most); }

    bool Less() const { return !m_lessOff; }

    // A frame shown at the board's pace. key: the settings chosen; ahead: the frames ahead they ask for (0 with Auto);
    // less: One frame less; mine: whether a late picture is these options' (else Auto takes its own off first); host:
    // the program's time for the frame; board: one of the board's frames in it
    bool Frame(int key, int ahead, bool less, bool mine, double host, double board) {
        // checks: as chosen, however long it takes
        static const bool off = std::getenv("SLUG_LAG_KEEP") || std::getenv("SLUG_LAG_FROM");
        if (off) return false;
        if (key != m_key) *this = Guard(), m_key = key;
        const int running = Ahead(ahead) + (less && Less());
        m_taken = ahead + less - running;
        if (m_up < kSoon) m_up++;
        // The first two seconds, of the program or of a new choice, are always uneven
        if (m_start < 120) return m_start++, false;
        if (!(ahead + less) || !mine) return m_late = 0, m_fits = 0, false;
        m_late = (m_late << 1 | (host > kFrameMs)) & 0x3FFFFFFF; // 30 pictures
        // The least late one's: a single long stall is not the rule
        if (host > kFrameMs) m_over = m_over > 0 ? std::min(m_over, host - kFrameMs) : host - kFrameMs;
        if (!m_late) m_over = 0;
        if (running && __builtin_popcount(m_late) >= 3) {
            const bool aheadWas = Ahead(ahead) > 0, lessWas = less && Less();
            if (m_up < kSoon) m_wait = std::min(m_wait * 2, 7200);
            const int off = std::max(1, board > 0 ? static_cast<int>(std::ceil(std::min(m_over / board, 9.0))) : 1),
                      had = Ahead(ahead);
            m_most = std::max(0, had - off);
            if (less && off > had) m_lessOff = true;
            m_taken = ahead + less - Ahead(ahead) - (less && Less());
            m_late = 0, m_fits = 0, m_over = 0;
            const int now = (aheadWas ? 1 : 0) | (lessWas && !Less() ? 2 : 0);
            if (now & ~m_told) m_say = now & ~m_told;
            m_told |= now;
            return true;
        }
        if (!m_taken) return false;
        // One that would not have fitted: a second longer
        m_fits = host + board <= 0.85 * kFrameMs ? m_fits + 1 : std::max(0, m_fits - 60);
        if (m_fits < m_wait) return false;
        if (less && m_lessOff)
            m_lessOff = false;
        else
            m_most = Ahead(ahead) + 1;
        m_taken--;
        m_up = 0, m_late = 0, m_fits = 0;
        return true;
    }

    int Taken() const { return m_taken; }

    // What the player is told, once for each choice (null: nothing new)
    const char *Say() {
        const int say = m_say;
        m_say = 0;
        return say & 1 ? "SKIP THE GAME'S DELAY: TURNED DOWN, PC TOO SLOW"
            : say      ? "SHOW IT A FRAME SOONER: TURNED OFF, PC TOO SLOW"
                       : nullptr;
    }

private:
    static constexpr int kSoon = 1800;
    int m_key = -1, m_most = 99, m_taken = 0, m_wait = 600, m_up = kSoon, m_fits = 0, m_start = 0;
    int m_told = 0, m_say = 0;
    bool m_lessOff = false;
    unsigned m_late = 0;
    double m_over = 0;
};

inline Guard guard;

// A check's: SLUG_LAG_LATE=FROM-TO=MS[,...]: in those frames one of the board's frames takes so long, else 2 ms; a
// picture takes 1 ms and that for each frame run, the `extra` ones ahead too
inline bool Pretend(long frame, int extra, double &host, double &board) {
    static const char *const at = std::getenv("SLUG_LAG_LATE");
    if (!at) return false;
    board = 2;
    for (const char *p = at; p; p = std::strchr(p, ','), p = p ? p + 1 : p) {
        long from = 0, to = 0;
        double ms = 0;
        if (std::sscanf(p, "%ld-%ld=%lf", &from, &to, &ms) == 3 && frame >= from && frame <= to) board = ms;
    }
    host = 1 + board * (1 + extra);
    return true;
}

// A check's: SLUG_LAG_FROM: the options do nothing before this frame
inline long From() {
    static const long from = std::getenv("SLUG_LAG_FROM") ? std::atol(std::getenv("SLUG_LAG_FROM")) : 0;
    return from;
}

// The picture shown never goes back: when fewer frames are run ahead than before, the last picture stays until the game
// has caught up with it
class Held {
public:
    bool Frame(long at) { // at: the frame the new picture is of. true: the last one stays
        if (at < m_last && m_last - at <= 8) return true;
        m_last = at;
        return false;
    }

    void Reset() { m_last = -1; }

private:
    long m_last = -1;
};

// The top right corner. choice: the FPS counter's; late: the frames of the last 60 in which the game had nothing new
inline std::string SpeedWords(int choice, double fps, int late) {
    char text[48];
    if (choice == 2)
        snprintf(text, sizeof text, "%.0f FPS  SPEED %d%%", fps, (60 - late) * 100 / 60);
    else
        snprintf(text, sizeof text, "%.0f FPS", fps);
    return text;
}

// The bottom line. game: the frames until the game's picture shows a press (0: not found yet); ahead: those taken off;
// portMs: from the press to the picture of the frame that has it handed to the screen (< 0: no press yet)
inline std::string LagWords(int game, int ahead, double portMs) {
    char text[128], off[32] = "";
    if (!game) return "INPUT LAG  PLAY FOR A MOMENT TO MEASURE IT";
    const int after = std::max(0, game - 1 - ahead);
    if (ahead) snprintf(off, sizeof off, " - %d", ahead);
    if (portMs < 0)
        snprintf(text, sizeof text, "INPUT LAG  GAME %d%s FRAMES  PROGRAM ? (PRESS A BUTTON)", game, off);
    else
        snprintf(text, sizeof text, "INPUT LAG %.0f MS  GAME %d%s FRAMES  PROGRAM %.0f MS", after * kFrameMs + portMs,
            game, off, portMs);
    return text;
}
} // namespace slug
