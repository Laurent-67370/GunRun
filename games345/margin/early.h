// Harmless placed things in Extended: created one margin of camera earlier, so they come in at the wide picture's edge
// as real objects instead of appearing inside it. A camera-list group is `wait T` ({00, length 4 or 6, T, ..}) followed
// by create entries (code 8). In the program copy the harmless ones of each group are moved in front of the rest (same
// bytes, same size, both halves keep their own order). The wait is then passed one margin early, and the list is held
// at the first other thing until the camera reaches T, so everything else runs at its own camera position and in its
// own order. No state of our own: the list pointer in work RAM says where it is. Harmless = a kind on the list below
// (looked at; its code reaches no writer of the camera lock or limit words), not counted (category >= 12), level x and
// y. NEOGEOMP_REACH=0 or NEOGEOMP_EARLY=0: off.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "demo.h" // SLUG_DEMO

namespace margin::early {
#ifndef MARGIN_GAME
#define MARGIN_GAME 3
#endif
#if MARGIN_GAME == 5
constexpr uint32_t kBranch = 0xE944C; // The wait's `bcc`
constexpr uint32_t kNext = 0xE919C, kCreate = 0xE9502, kMainReturn = 0xE91B0;
// lizard, crates, item boxes, vines, prisoners, tied hostages, birds, sandbags, barrel, block, prisoner in a bush
constexpr uint16_t kKinds[] = {0x002C, 0x0030, 0x0034, 0x0054, 0x0058, 0x0214, 0x0218, 0x021C, 0x0224, 0x022C, 0x0230,
    0x023C, 0x0244, 0x0248, 0x0328, 0x0330, 0x0344};
// Mission 2's bridge pieces (stands.h has them): their groups stay as they are
constexpr uint32_t kKeep[] = {0xF8A66, 0xF8B66};
constexpr uint32_t kCamera = 0x5418; // From a5
constexpr uint32_t kBlock = 0;       // No kind here marks ground
#else
constexpr uint32_t kBranch = 0x8479A;
constexpr uint32_t kCamera = 0x6D16; // From a5
// Stone blocks and pillars (030C, 0310) mark their own ground when first run, and the writer (0B1D96) leaves out
// columns from screen x 416 on. kBlock is the `bcs` that already lets the block try again next frame.
constexpr uint32_t kBlock = 0x39062;
constexpr uint32_t kNext = 0x84462, kCreate = 0x84850, kMainReturn = 0x84476;
// crate, chest, prisoners, stone block, ruined pillars, DANGER barrel, taxi, roof rubble, snowman, sign, roofs, snow
// logs, vending machine, phone booth, numbered sign
constexpr uint16_t kKinds[] = {0x0024, 0x0028, 0x02B8, 0x02BC, 0x030C, 0x0310, 0x0338, 0x033C, 0x0348, 0x0388, 0x03A4,
    0x03BC, 0x04E8, 0x04EC, 0x04F8, 0x04FC, 0x0614};
constexpr uint32_t kKeep[] = {0};
#endif
inline int pad = 0;
inline const bool logging = std::getenv("NEOGEOMP_EARLYLOG") != nullptr;
// level x of the blocks the cartridge itself places beyond that edge: theirs are left as they are
inline std::vector<uint16_t> farBlocks;

inline bool marks(unsigned kind) { return kBlock && (kind == 0x030C || kind == 0x0310); }

inline bool listed(unsigned kind) {
    for (const uint16_t k : kKinds)
        if (k == kind) return true;
    return false;
}

// The entry at p, in a group behind `wait at`
// a plain camera wait starts at p
template <class Read8> inline bool waits(uint32_t p, Read8 read) {
    return read(p) == 0 && (read(p + 1) == 4 || read(p + 1) == 6);
}

template <class Read8> inline bool movable(uint32_t p, unsigned at, Read8 read) {
    if (read(p) != 8 || read(p + 1) < 10 || read(p + 2) < 12 || (read(p + 3) & 3)) return false;
    const int x = int(int16_t(read(p + 4) << 8 | read(p + 5))) - int(at);
    const unsigned kind = read(p + 8) << 8 | read(p + 9);
    return x >= 280 && x < 352 + pad && (!marks(kind) || x <= 384) && listed(kind);
}

// Once, when Extended is first on: in every group, the movable entries first
inline void arrange(std::vector<uint8_t> &program) {
    static bool done = false;
    if (done || !pad) return;
    done = true;
    auto read = [&](uint32_t a) { return a < program.size() ? unsigned(program[a]) : 0xffu; };
    int groups = 0;
    for (uint32_t a = 0; a + 16 < program.size(); a += 2) {
        if (!waits(a, read)) continue;
        const unsigned at = read(a + 2) << 8 | read(a + 3);
        std::vector<uint8_t> first, rest;
        uint32_t p = a + read(a + 1);
        bool late = false, keep = false;
        for (int n = 0; n < 32; n++) {
            const unsigned len = read(p + 1);
            if (read(p) != 8 || len < 10 || len > 64 || (len & 1) || read(p + 3) > 15 || p + len > program.size())
                break;
            for (const uint32_t k : kKeep)
                if (k && k == p) keep = true;
            const unsigned x = read(p + 4) << 8 | read(p + 5);
            if (marks(read(p + 8) << 8 | read(p + 9)) && int(int16_t(x)) - int(at) > 384)
                farBlocks.push_back(uint16_t(x));
            const bool m = movable(p, at, read);
            if (m && !rest.empty()) late = true;
            auto &to = m ? first : rest;
            to.insert(to.end(), program.begin() + p, program.begin() + p + len);
            p += len;
        }
        if (!late || keep) continue;
        first.insert(first.end(), rest.begin(), rest.end());
        demo::keep(program, a, a + read(a + 1), first); // demos have the cartridge's order
        std::copy(first.begin(), first.end(), program.begin() + a + read(a + 1));
        groups++;
        if (logging) std::fprintf(stderr, "ARRANGE %06X wait %u\n", unsigned(a), at);
    }
    if (logging) std::fprintf(stderr, "ARRANGED %d\n", groups);
}

inline void set(int margin) {
    static const char *e = std::getenv("NEOGEOMP_EARLY"), *r = std::getenv("NEOGEOMP_REACH");
    pad = margin > 0 && !(e && *e == '0') && !(r && *r == '0') ? margin : 0;
}

// The list stands at p: is it behind movable entries of a group whose own wait the camera has not reached?
template <class Read8> inline bool held(uint32_t p, unsigned camera, Read8 read) {
    auto word = [&](uint32_t a) { return unsigned(read(a) << 8 | read(a + 1)); };
    for (uint32_t back = 14; back < 512 && back < p; back += 2) {
        const uint32_t w = p - back;
        if (!waits(w, read)) continue;
        const unsigned at = word(w + 2);
        uint32_t q = w + read(w + 1);
        int n = 0;
        while (q < p && movable(q, at, read)) q += read(q + 1), n++;
        if (q != p || !n) continue;
        if (movable(p, at, read)) return false;
        // A later plain wait may itself be passed early: nothing lies between
        if (waits(p, read) && word(p + 2) >= at) return false;
        return camera < at;
    }
    return false;
}

// Before the instruction at `at` runs. true in `carry`: clear the wait's carry (pass it).
template <class Read8>
inline void hook(uint32_t at, uint32_t *d, const uint32_t *a, bool &carry, unsigned long long frame, Read8 read) {
    auto word = [&](uint32_t x) { return unsigned(read(x) << 8 | read(x + 1)); };
    const uint32_t p = a[0] & 0xffffff;
    const unsigned camera = word((a[5] + kCamera) & 0xffffff);
    if (kBlock && at == kBlock) { // a6: the block; its list {x, y, columns, rows} in cells
        const uint32_t o = a[6] & 0xffffff, rec = word(o + 0x38) << 16 | word(o + 0x3a);
        const uint32_t list = word(o + 0x72) << 16 | word(o + 0x74);
        const uint16_t x = uint16_t(word(o + 0x28));
        for (const uint16_t f : farBlocks)
            if (f == x) return;
        const int col = (int16_t(x) >> 3) + int16_t(word(list)) + int16_t(word(list + 4)) - 1;
        if (pad && int16_t(uint16_t(8 * col + word(rec + 0x14) + 0x60)) >> 3 >= 64) {
            carry = true;
            if (logging) std::fprintf(stderr, "HOLDBLOCK %llu x %u\n", frame, unsigned(x));
        }
    } else if (at == kBranch) { // a0: the wait, d0: the camera
        const unsigned t = word(p + 2), c = d[0] & 0xffff;
        if (pad && c < t && c + pad >= t && movable(p + read(p + 1), t, read)) carry = false;
    } else if (at == kNext) { // d7: the next code; 0x10 ends this frame's run, a0 kept
        if (pad && held(p, camera, read)) d[7] = (d[7] & ~0xffu) | 0x10;
    } else if (at == kCreate) { // d0: the code of the entry about to be created
        const uint32_t sp = a[7] & 0xffffff;
        if ((word(sp) << 16 | word(sp + 2)) != kMainReturn) return;
        if (pad && held(p, camera, read))
            d[0] = (d[0] & ~0xffu) | 0x10;
        else if (logging && read(p) == 8)
            std::fprintf(stderr, "ENT %llu %06X kind %04X cat %u cam %u\n", frame, unsigned(p), word(p + 8),
                read(p + 2), camera);
    }
}
} // namespace margin::early
