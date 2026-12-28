// SPDX-License-Identifier: GPL-3.0-only
// A demo is a recording of button presses: it plays as recorded only with the cartridge's own limits and its own
// moments of making things. So everything Extended changes in the GAME (not the picture) holds only while somebody
// plays: the system ROM's user mode, work RAM 10FDAF, is 2 from the moment Start is taken until the game is over
// (arcade and home console), and 0 or 1 in the logo, title, demos, scores. Read from work RAM each frame, so a loaded
// state needs nothing of its own.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace margin::demo {
inline bool playing(const uint8_t *ram) { return ram[0xFDAF] == 2; }

// The object that walks the mission's camera list: its routine, where it keeps its place, and the list table (0: the
// place is an address; otherwise the list's number and how far in)
#ifndef MARGIN_GAME
#define MARGIN_GAME 3
#endif
#if MARGIN_GAME == 5
constexpr uint32_t kWalker = 0xE9176, kPlace = 0x76, kLists = 0;
#elif MARGIN_GAME == 4
constexpr uint32_t kWalker = 0x84416, kPlace = 0x6A, kLists = 0x2CC;
#else
constexpr uint32_t kWalker = 0x15CD0, kPlace = 0x6A, kLists = 0x1000;
#endif
// The groups of the camera lists that early.h put in another order: both orders. `wait` is the group's wait, `at` its
// first entry
struct Group {
    uint32_t wait, at;
    std::vector<uint8_t> own, wide;
    bool on;
};

inline std::vector<Group> groups;

inline void keep(const std::vector<uint8_t> &program, uint32_t wait, uint32_t at, const std::vector<uint8_t> &wide) {
    groups.push_back({wait, at, {program.begin() + at, program.begin() + at + wide.size()}, wide, true});
}

// The order for playing or for a demo. A group that a list walker waits at or stands in keeps its order until it has
// left it (or is gone): the entries differ in length, so its place would point into the middle of one.
inline void choose(std::vector<uint8_t> &program, const uint8_t *ram, bool play) {
    static const bool logging = std::getenv("NEOGEOMP_EARLYLOG") != nullptr;
    bool any = false;
    for (const Group &group : groups) any |= group.on != play;
    if (!any) return;
    auto rom = [&](uint32_t a) {
        return a + 4 <= program.size()
            ? uint32_t(program[a] << 24 | program[a + 1] << 16 | program[a + 2] << 8 | program[a + 3])
            : 0u;
    };
    auto mem = [&](uint32_t a) { return uint32_t(ram[a] << 24 | ram[a + 1] << 16 | ram[a + 2] << 8 | ram[a + 3]); };
    std::vector<uint32_t> places;
    for (uint32_t o = 0; o + kPlace + 4 <= 0x10000; o += 2)
        if (mem(o) == kWalker) {
            const uint32_t v = mem(o + kPlace);
            places.push_back(kLists ? rom(kLists + 8 * (v >> 16) + 4) + (v & 0xFFFF) : v);
        }
    int held = 0, done = 0;
    for (Group &group : groups)
        if (group.on != play) {
            bool in = false;
            for (const uint32_t p : places) in |= p >= group.wait && p < group.at + group.own.size();
            if (in) {
                held++;
                continue;
            }
            const auto &to = play ? group.wide : group.own;
            std::copy(to.begin(), to.end(), program.begin() + group.at);
            group.on = play;
            done++;
        }
    if (logging)
        std::fprintf(stderr, "DEMO play %d: %d groups changed, %d held, %d walkers\n", int(play), done, held,
            int(places.size()));
}
} // namespace margin::demo
