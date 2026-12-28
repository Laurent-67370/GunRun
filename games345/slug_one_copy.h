// SPDX-License-Identifier: GPL-3.0-only
// Linux, before all else in video_lag.cpp and msN/m68k.cpp: what the sides remember is one ordinary copy, not one for
// each thread. It is 5 MB, and glibc takes a thread's own variables out of its stack: the libraries' threads with small
// stacks could not start, or had next to none left. Only the game's thread comes here: the 60fps picture's thread has
// the variables of its own copy of the drawing (msN/shared60.cpp).
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// neogeo.cpp: this one stays each thread's own
namespace neogecomp {
class NeoGeo;
extern thread_local NeoGeo *slugRedraw;
} // namespace neogecomp

#ifdef __APPLE__ // tools/mac.py
#define thread_local __attribute__((section("__DATA,slugtls")))
#else
#define thread_local __attribute__((section("slugtls"))) // between slug_tls_lo and slug_tls_hi: tools/linux.py
#endif
