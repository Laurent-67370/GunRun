// Player shots over the whole wide picture (Extended only, off with NEOGEOMP_REACH=0), as in Metal Slug 2 and X.
// The cartridge deletes a bullet (pistol, heavy and dual machine gun, the vehicle's machine gun) once its screen x
// leaves 0..319 and stops the laser at x 16 / 304. The program is NOT rewritten: the branch after each of these tests
// is decided here (machine/m68k.cpp calls branch()), and only for the player's own shots, told by the object's parent
// (+0xC): the bullets are filed under the mission's script object, the laser under the soldier. Every other object that
// runs the same code (4: the pistol bullets of the object at 648xx) keeps the cartridge's bound. Terrain tests (B1C9E,
// B1D1C in 4), shared with the enemies, are not widened. A later translation of 4 and 5 must leave these branches to
// the interpreter.
#pragma once
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace margin::shots {
#ifndef MARGIN_GAME
#define MARGIN_GAME 3
#endif
#if MARGIN_GAME == 4
constexpr uint32_t kX = 0x3C, kBullet[2] = {0x7A4EC, 0x7A7CA}, kLaserLeft = 0x8A340, kLaserRight = 0x8A34A;
constexpr uint32_t kScript = 0x100C0C, kSoldier[2] = {0x100CBC, 0x100D6C},
                   kTest[] = {0x7A4E8, 0x7A7C6, 0x8A33A, 0x8A344};
#elif MARGIN_GAME == 5
constexpr uint32_t kX = 0x42, kBullet[2] = {0x2517A, 0x25466}, kLaserLeft = 0x2F52E, kLaserRight = 0x2F538;
constexpr uint32_t kScript = 0x100BF4, kSoldier[2] = {0x100CB8, 0x100DA8},
                   kTest[] = {0x25176, 0x25462, 0x2F528, 0x2F532};
#else
constexpr uint32_t kX = 0, kBullet[2] = {0, 0}, kLaserLeft = 0, kLaserRight = 0;
constexpr uint32_t kScript = 0, kSoldier[2] = {0, 0}, kTest[] = {0, 0, 0, 0};
#endif
inline int pad = 0; // 0: the cartridge's own bounds

inline void frame(std::vector<uint8_t> &program, int margin) {
#if MARGIN_GAME == 4 || MARGIN_GAME == 5
    static const char *only = std::getenv("NEOGEOMP_SHOTS"); // 0: the cartridge's shots, for before|after checks
    auto get = [&](uint32_t a) { return unsigned(program[a] << 8 | program[a + 1]); };
    pad = 0;
    if ((only && *only == '0') || program.size() < 0x100000) return;
    if (get(kTest[0]) != 0x0C40 || get(kTest[1]) != 0x0C40 || get(kTest[2]) != 0x0C6E || get(kTest[3]) != 0x0C6E)
        return;
    pad = margin;
#else
    (void)program;
    (void)margin;
#endif
}

// The player's shot? (a: the object, ram: work RAM from 100000, big endian)
inline bool mine(uint32_t parent, bool laser) {
    return laser ? parent == kSoldier[0] || parent == kSoldier[1] : parent == kScript;
}

// At the branch at `at`: true if the condition is decided here; `taken` says how
template <class Read16> inline bool branch(uint32_t at, uint32_t object, uint32_t d0, Read16 read, bool &taken) {
    const bool bullet = at == kBullet[0] || at == kBullet[1];
    if (!bullet && at != kLaserLeft && at != kLaserRight) return false;
    const uint32_t parent = (uint32_t(read(object + 0xC)) << 16) | read(object + 0xE);
    if (!mine(parent, !bullet)) return false;
    // bcs: on the picture
    if (bullet) {
        taken = uint16_t(d0 + pad) < 320 + 2 * pad;
        return true;
    }
    const int x = int16_t(read(object + kX));
    taken = at == kLaserLeft ? x <= -16 - pad : x >= 336 + pad; // ble / bge: the beam stops
    return true;
}
} // namespace margin::shots
