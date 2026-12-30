// The clock of a Speedrun (training/slug_attack.h), the same in all eight games: each game only says what it sees in a
// frame (Look). It starts as the player's feet touch the ground at the beginning of Mission 1 and stops with the last hit
// on the last boss. It counts the board's own frames: slowdown is in the time, our menu is not. Never writes to the game.
#pragma once
#include <cstdint>
#include <cstdio>
#include <string>

namespace slugtimer {
struct Look {
    bool lands = false;  // Mission 1: the player stands on the ground and can move
    bool beaten = false; // The last boss has had the last hit
    bool plays = false;  // Player 1 plays
    bool asked = false;  // ... or is at the CONTINUE count
};

// Where the time is, at the right: below the FPS counter, player 2's score and the marks of a recording, above GO!
constexpr float kPlace = 0.225f;

// M:SS.CC, from an hour on H:MM:SS.CC
inline std::string Clock(uint64_t frames, double rate) {
    const auto all = static_cast<uint64_t>(static_cast<double>(frames) * 100 / rate + 1e-6);
    const auto part = [all](uint64_t by, uint64_t of) { return static_cast<unsigned>(all / by % of); };
    char text[32];
    if (all >= 360000)
        std::snprintf(text, sizeof text, "%u:%02u:%02u.%02u", static_cast<unsigned>(all / 360000), part(6000, 60),
            part(100, 60), part(1, 100));
    else
        std::snprintf(text, sizeof text, "%u:%02u.%02u", part(6000, 60), part(100, 60), part(1, 100));
    return text;
}

struct Timer {
    enum State { kWaits, kRuns, kStands };

    struct Run {
        State state = kWaits;
        uint64_t frames = 0;
        int continues = 0;
        bool asked = false; // At the CONTINUE count
    } now;

    // A frame was played, or a few at once. The same number again: that frame was run once more with other controls
    void Step(uint64_t frame, const Look &look) {
        if (at != kNowhere && frame == at)
            now = before;
        else
            last = at;
        before = now;
        at = frame;
        if (now.state == kWaits && look.lands)
            now.state = kRuns;
        else if (now.state == kRuns)
            now.frames += last != kNowhere && frame > last ? frame - last : 1;
        if (now.state != kRuns) return;
        if (look.beaten) now.state = kStands;
        now.continues += now.asked && look.plays;
        now.asked = look.asked || (now.asked && !look.plays); // (something may come between: a picture without either)
    }

private:
    static constexpr uint64_t kNowhere = ~0ull;
    Run before;
    uint64_t at = kNowhere, last = kNowhere;
};
} // namespace slugtimer
