/* From neogecomp by Tommy McLeroy (GPL-3.0). Modified by deaconblue5 for GunRun, December 2026. */
// What neogecomp's game facts use of runtime/native68k.h: the CPU at a hook, and hooks by address (slug_nc.cpp runs
// them from the players' interpreter).
#pragma once
#include "game.h"

namespace neogecomp {
struct M68K {
    uint32_t d[8], a[8], pc;
    Bus &bus;
    uint32_t flagC; // 0 or 1
    uint32_t Pop32();
};
using HookFn = bool (*)(M68K &c);
void AddHook(uint32_t address, const char *name, HookFn fn);

inline void Return(M68K &c) { c.pc = c.Pop32(); }
} // namespace neogecomp
