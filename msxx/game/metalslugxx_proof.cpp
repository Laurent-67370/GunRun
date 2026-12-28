// Tests only (control file): two records, one line or one record at every picture.
//   pairs <file>   the picture against the one before: "step differing-pixels left top right bottom"
//   logic <file>   every step: camera, mission, time, scores, lives, both players, and every living object with its place and health
//   rate <file>    once a second: "seconds steps pictures" of that second (30 steps = full speed), then map, camera x y, living
//                  objects, objects in use, the PC's processor load in %, this program's share of it in %
//   state <file>   the game's memory 0x82BD0000-0x82DE0000 as one 64-bit sum per 4 KB, once per game step
#include <chrono>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <rex/graphics/graphics_system.h>
#include <rex/runtime.h>
#include <rex/system/kernel_state.h>
#include <rex/ui/presenter.h>

uint32_t msxx_wide_map(uint32_t* loads);

namespace metalslugxx {
namespace {
constexpr uint32_t kFrom = 0x82BD0000, kTo = 0x82DE0000, kSteps = 0x82CF1954;
std::mutex g_lock;
FILE *g_pairs = nullptr, *g_state = nullptr, *g_rate = nullptr, *g_steps = nullptr, *g_logic = nullptr;
}  // namespace
void ProofStart(const std::string& what, const std::string& file) {
  std::lock_guard lock(g_lock);
  FILE*& f = what == "pairs" ? g_pairs : what == "rate" ? g_rate : what == "logic" ? g_logic : g_state;
  if (f) std::fclose(f);
  if (what == "rate") {
    if (g_steps) std::fclose(g_steps);
    g_steps = file == "off" ? nullptr : std::fopen((file + ".steps").c_str(), "w");
  }
  f = file == "off" ? nullptr : std::fopen(file.c_str(), what == "state" ? "wb" : "w");
}
void ProofStep(rex::Runtime* runtime) {
  std::lock_guard lock(g_lock);
  if (!g_pairs && !g_state && !g_rate && !g_logic) return;
  const uint8_t* mem = rex::system::kernel_state()->memory()->virtual_membase();
  uint32_t step;
  std::memcpy(&step, mem + kSteps, 4);
  step = __builtin_bswap32(step);
  static uint32_t last = ~0u;
  if (g_rate) {
    using Clock = std::chrono::steady_clock;
    static const Clock::time_point start = Clock::now();
    static Clock::time_point since = start;
    static uint32_t from = step, pictures = 0;
    ++pictures;
    // <file>.steps: every step: "seconds pictures ms cycles-of-this-thread cycles-of-the-program (millions) time counter"
    static uint32_t at = step, shown = 0;
    static Clock::time_point then = start;
    static uint64_t mine0 = 0, whole0 = 0;
    static uint32_t asked = 0;  // the passes the game itself wants for this step (2; more in its slow motion)
    ++shown;
    if (step != at) {
      uint64_t mine = 0, whole = 0;
      QueryThreadCycleTime(GetCurrentThread(), &mine);
      QueryProcessCycleTime(GetCurrentProcess(), &whole);
      const auto now = Clock::now();
      if (g_steps) std::fprintf(g_steps, "%.3f %u %.1f %.1f %.1f %u %u\n", std::chrono::duration<double>(now - start).count(), shown,
                                std::chrono::duration<double, std::milli>(now - then).count(), (mine - mine0) / 1e6, (whole - whole0) / 1e6, step - at, asked);
      asked = 0;
      at = step; shown = 0; then = now; mine0 = mine; whole0 = whole;
    }
    asked = std::max<uint32_t>(asked, mem[0x82D29BA2]);
    if (const double s = std::chrono::duration<double>(Clock::now() - since).count(); s >= 1) {
      static uint64_t idle0, all0, own0;
      FILETIME i, k, u, c, e, ok, ou;
      GetSystemTimes(&i, &k, &u);
      GetProcessTimes(GetCurrentProcess(), &c, &e, &ok, &ou);
      auto n = [](const FILETIME& t) { return uint64_t(t.dwHighDateTime) << 32 | t.dwLowDateTime; };
      const uint64_t idle = n(i), all = n(k) + n(u), own = n(ok) + n(ou);
      const double span = double(all - all0) + 1;
      auto w = [&](uint32_t a) { return int(int16_t(mem[a] << 8 | mem[a + 1])); };
      int living = 0, used = 0;
      uint32_t loads = 0;
      for (uint32_t o = 0x82D7D6A0, z = 0; z < 255; ++z, o += 196) {
        uint32_t h; std::memcpy(&h, mem + o + 8, 4); h = __builtin_bswap32(h);
        if (h && h != 0x822060D8) { ++used; living += w(o + 140) > 0; }
      }
      std::fprintf(g_rate, "%.1f %.1f %.1f map %d mission %d camera %d %d living %d used %d pc %.0f own %.0f\n",
                   std::chrono::duration<double>(since - start).count(), (step - from) / s, pictures / s, int(msxx_wide_map(&loads)), mem[0x82D29B77] + 1,
                   w(0x82D74750), w(0x82D74754), living, used, 100 - 100 * (idle - idle0) / span, 100 * (own - own0) / span);
      idle0 = idle; all0 = all; own0 = own;
      std::fflush(g_rate);
      since = Clock::now();
      from = step;
      pictures = 0;
    }
  }
  if (g_state && step != last) {
    std::vector<uint64_t> sums{step};
    for (uint32_t a = kFrom; a < kTo; a += 4096) {
      uint64_t h = 1469598103934665603ull;
      for (uint32_t i = 0; i < 4096; i += 8) {
        uint64_t v;
        std::memcpy(&v, mem + a + i, 8);
        h = (h ^ v) * 1099511628211ull;
        h ^= h >> 29;
      }
      sums.push_back(h);
    }
    std::fwrite(sums.data(), 8, sums.size(), g_state);
    std::fflush(g_state);
  }
  if (g_logic && step != last) {
    const auto r32 = [&](uint32_t a) { uint32_t v; std::memcpy(&v, mem + a, 4); return __builtin_bswap32(v); };
    const auto r16 = [&](uint32_t a) { return unsigned(mem[a] << 8 | mem[a + 1]); };
    const auto ok = [](uint32_t a) { return a >= 0x82000000 && a < 0x84000000; };
    std::fprintf(g_logic, "%u kind %u m%u cam %08X %08X time %02X score %08X %08X lives %u %u |", step, mem[0x82DD00E0], mem[0x82D29B77],
                 r32(0x82D74750), r32(0x82D74754), mem[0x82D744AA], r32(0x82D74770), r32(0x82D74780), mem[0x82CF1CF7], mem[0x82CF1CF8]);
    for (uint32_t p : {0x82BD3E58u, 0x82BD3F20u})
      if (const uint32_t q = r32(p + 0x88); ok(q)) std::fprintf(g_logic, " P %08X %08X", r32(q + 0x18), r32(q + 0x1C));
    for (int i = 0; i < 255; ++i) {
      const uint32_t o = 0x82D7D6A0 + i * 196, h = r32(o + 8), q = r32(o + 0x88);
      if (h && h != 0x822060D8 && ok(q)) std::fprintf(g_logic, " %d:%08X %08X %08X %u", i, h, r32(q + 0x18), r32(q + 0x1C), r16(o + 0x8C));
    }
    std::fputc('\n', g_logic);
  }
  last = step;
  if (g_pairs) {
    static rex::ui::RawImage before;
    rex::ui::RawImage now;
    auto* gs = static_cast<rex::graphics::GraphicsSystem*>(runtime->graphics_system());
    if (!gs || !gs->presenter() || !gs->presenter()->CaptureGuestOutput(now) || !now.width) return;
    if (before.width == now.width && before.height == now.height && before.stride == now.stride) {
      uint32_t n = 0, l = now.width, t = now.height, r = 0, b = 0;
      for (uint32_t y = 0; y < now.height; ++y) {
        const uint8_t *p = &before.data[y * now.stride], *q = &now.data[y * now.stride];
        if (!std::memcmp(p, q, size_t(now.width) * 4)) continue;
        for (uint32_t x = 0; x < now.width; ++x)
          if (std::memcmp(p + x * 4, q + x * 4, 3)) {
            ++n;
            if (x < l) l = x;
            if (x > r) r = x;
            if (y < t) t = y;
            if (y > b) b = y;
          }
      }
      std::fprintf(g_pairs, "%u %u %u %u %u %u\n", step, n, n ? l : 0, n ? t : 0, r, b);
      std::fflush(g_pairs);
    }
    before = std::move(now);
  }
}
}  // namespace metalslugxx
