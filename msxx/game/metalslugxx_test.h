// Hidden test runs: reads commands from the file named by env MSXX_CTL (it may
// grow while the game runs). Inert when the variable is not set.
//   hold <hexmask> <ms>   press P1 buttons (bits of KbBit), then release
//   wait <ms> | shot <file.png> | mark <text> | perf <file.csv|off> | heap | quit
#pragma once
#include <algorithm>
#include <vector>
#include <fstream>
#include <rex/system/kernel_state.h>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <thread>

#include <rex/cvar.h>
#include <rex/logging/macros.h>
#include <rex/perf/counter.h>
#include <rex/ui/windowed_app_context.h>

#include "metalslugxx_shade.h"
#include "metalslugxx_screenshot.h"
#include "metalslugxx_bot.h"
#include "metalslugxx_menu.h"
#include "metalslugxx_capture.h"
#include <rex/options.h>
#include <rex/ui/d3d12/d3d12_hdr.h>
#include <rex/ui/d3d12/d3d12_shade.h>
#include <rex/ui/presenter.h>

void msxx_reach_record(const std::string& file);
void msxx_rumble_record(const std::string& file);
void msxx_arm(int weapon);

void msxx_fps_log(const char* file);
void msxx_ghost_log(const char* file);
uint32_t msxx_ghost_due();
void msxx_script(const std::string& keys, const std::string& out);
bool msxx_script_done();
extern std::function<uint32_t()> msxx_script_bot;
namespace metalslugxx {
int Where();  // metalslugxx_options.cpp
void ProofStart(const std::string& what, const std::string& file);  // metalslugxx_proof.cpp
// Heap faults end the process without reaching the unhandled-exception filter; leave a raw
// module+offset stack in fault.txt (no allocation, no locks).
inline LONG CALLBACK TestFaultTrace(EXCEPTION_POINTERS* info) {
  if (info->ExceptionRecord->ExceptionCode != 0xC0000374) return EXCEPTION_CONTINUE_SEARCH;
  void* pc[40];
  const int n = CaptureStackBackTrace(0, 40, pc, nullptr);
  HANDLE f = CreateFileA("fault.txt", GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
  for (int i = 0; i < n; ++i) {
    HMODULE m = nullptr;
    char name[MAX_PATH] = "?", line[MAX_PATH + 40];
    GetModuleHandleExA(6, static_cast<const char*>(pc[i]), &m);
    if (m) GetModuleFileNameA(m, name, sizeof(name));
    const char* base = strrchr(name, '\\');
    const int len = wsprintfA(line, "%s %I64x\n", base ? base + 1 : name,
                              reinterpret_cast<ULONG64>(pc[i]) - reinterpret_cast<ULONG64>(m));
    DWORD done;
    WriteFile(f, line, len, &done, nullptr);
  }
  CloseHandle(f);
  return EXCEPTION_CONTINUE_SEARCH;
}

inline void StartTestControl(std::function<rex::Runtime*()> runtime, rex::ui::WindowedAppContext& ctx,
                             std::function<void()> close) {
  const char* path = std::getenv("MSXX_CTL");
  if (!path) return;
  AddVectoredExceptionHandler(1, TestFaultTrace);
  std::thread([runtime, &ctx, close, file = std::string(path)] {
    struct Keep { uint32_t addr; uint8_t bits; };
    uint32_t p2 = 0;
    std::vector<Keep> keep;  // bits held set in guest bytes, renewed every few ms
    auto mem = [](uint32_t a) { return rex::system::kernel_state()->memory()->virtual_membase() + a; };
    auto nap = [&](int ms) {
      const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
      do {
        for (const Keep& k : keep) *mem(k.addr) |= k.bits;
        std::this_thread::sleep_for(std::chrono::milliseconds(std::min(ms, 4)));
      } while (std::chrono::steady_clock::now() < end);
    };
    // Counts the game's scene updates (30 a second), so that two runs can press at the same frame.
    auto frames = [&](int n) {
      auto now = [&] { return __builtin_bswap32(*reinterpret_cast<uint32_t*>(mem(0x82CF1954))); };
      const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(n * 34 + 5000);
      for (uint32_t t = now() + n; int32_t(t - now()) > 0 && std::chrono::steady_clock::now() < end;) nap(1);
    };
    auto t0 = std::chrono::steady_clock::now();
    rex::cvar::SetFlagByName("kb_test_mask", "0");
    size_t done = 0;
    for (;;) {
      std::ifstream f(file, std::ios::binary);
      std::string all((std::istreambuf_iterator<char>(f)), {});
      size_t nl = all.find('\n', done);
      if (all.size() <= done || nl == std::string::npos) {
        nap(20);
        continue;
      }
      std::istringstream line(all.substr(done, nl - done));
      done = nl + 1;
      std::string cmd, a;
      int ms = 0;
      line >> cmd >> a >> ms;
      REXLOG_INFO("test: camera {} +{} ms: {} {} {}",
                  cmd == "shot" && rex::system::kernel_state()  // guest memory is not mapped at start-up
                      ? int16_t(__builtin_bswap16(*reinterpret_cast<uint16_t*>(mem(0x82D74750)))) : 0,
                  std::chrono::duration_cast<std::chrono::milliseconds>(
                      std::chrono::steady_clock::now() - t0).count(), cmd, a, ms);
      if (cmd == "wait") {
        nap(std::atoi(a.c_str()));
      } else if (cmd == "hold") {
        rex::cvar::SetFlagByName("kb_test_mask", std::to_string(std::stoul(a, nullptr, 16)));
        nap(ms);
        rex::cvar::SetFlagByName("kb_test_mask", "0");
        nap(60);
      } else if (cmd == "pad") {  // pad <hex Xbox button bits, 0 = let go> : as a real pad, through the player's own buttons
        rex::cvar::SetFlagByName("pad_test_mask", std::to_string(std::stoul(a, nullptr, 16)));
      } else if (cmd == "where") {  // how many pictures so far, and how far the step of the last one got
        REXLOG_INFO("test: where {}", Where());
      } else if (cmd == "device") {  // device <0 keyboard, 1 Xbox, 2 PlayStation, 3 Nintendo, 4 another> : as if player 1 used it now
        rex::options::device = std::atoi(a.c_str());
      } else if (cmd == "fwait") {  // fwait <game frames>
        frames(std::atoi(a.c_str()));
      } else if (cmd == "script") {  // script <keys file> x <record> : see metalslugxx_ghost.h; waits for its end
        std::string out;
        line >> out;
        msxx_script(a, out);
        for (int i = 0; i < 2400 && !msxx_script_done(); ++i) nap(100);
      } else if (cmd == "botscript") {  // botscript <steps> <weak after> <record> : the bot on the game's own thread, step by step
        std::string out;
        line >> out;
        auto bot = std::make_shared<Bot>(mem(0), nullptr, out + "_bot");
        msxx_script_bot = [bot, weak = ms] { bot->Protect(); return bot->Step(0, weak); };
        msxx_script(a, out + ".rec");
        for (int i = 0; i < 2400 && !msxx_script_done(); ++i) nap(100);
        msxx_script_bot = nullptr;
      } else if (cmd == "until") {  // until <hex guest address> <byte value> : waits for a moment of the game itself
        while (*mem(uint32_t(std::stoul(a, nullptr, 16))) != ms) nap(1);
      } else if (cmd == "fhold") {  // fhold <hex mask> <game frames>
        rex::cvar::SetFlagByName("kb_test_mask", std::to_string(std::stoul(a, nullptr, 16)));
        frames(ms);
        rex::cvar::SetFlagByName("kb_test_mask", "0");
      } else if (cmd == "speed") {  // speed <n> : the whole game n times as fast
        rex::chrono::Clock::set_guest_time_scalar(std::atof(a.c_str()));
      } else if (cmd == "set") {  // set <setting> <value>
        rex::cvar::SetFlagByName(a, std::to_string(ms));
      } else if (cmd == "reach") {  // reach <file> : see metalslugxx_reach.cpp
        msxx_reach_record(a);
      } else if (cmd == "arm") {  // arm x <weapon> : player 1 picks this weapon up
        msxx_arm(ms);
      } else if (cmd == "rumble") {  // rumble <file> : see metalslugxx_reach.cpp
        msxx_rumble_record(a);
      } else if (cmd == "menu") {  // menu <keys> : see metalslugxx_menu.h
        for (const char k : a) { MenuTest(std::string(1, k)); nap(40); }
      } else if (cmd == "capture") {  // capture video|last|shot
        a == "video" ? CaptureVideo() : a == "last" ? CaptureLast() : CaptureShot();
      } else if (cmd == "pairs" || cmd == "state" || cmd == "logic" || cmd == "rate") {
        ProofStart(cmd, a);
      } else if (cmd == "ghostlog") {
        msxx_ghost_log(a.c_str());
      } else if (cmd == "fpslog") {
        msxx_fps_log(a.c_str());
      } else if (cmd == "shade") {  // shade <preset.slangp|off>
        ShadeOnly(a == "off" ? "" : a);
      } else if (cmd == "shadeshot") {  // the picture after the shader
        rex::ui::RawImage p;
        if (rex::ui::CaptureShaded(p.data, p.width, p.height)) { p.stride = size_t(p.width) * 4; WritePicture(a, p); }
        else REXLOG_WARN("test: no shaded picture");
      } else if (cmd == "hdrshot") {  // the picture as the HDR surface got it (scripts/hdrpng.py)
        REXLOG_INFO("test: hdrshot {} -> {}", a, rex::ui::CaptureHdr(a));
      } else if (cmd == "menushot") {
        MenuShot(a);
      } else if (cmd == "away") {  // away 1 : as if the player went to another window
        rex::options::away = a == "1";
      } else if (cmd == "bot") {  // see metalslugxx_bot.h
        int every = 0, last = 99, weak = 300;
        line >> every >> last >> weak;
        Bot bot(mem(0), runtime(), a);
        auto now = [&] { return __builtin_bswap32(*reinterpret_cast<uint32_t*>(mem(0x82CF1954))); };
        auto alive = std::chrono::steady_clock::now();
        uint32_t t = now();
        for (int i = 0; i < ms;) {
          bot.Protect();
          for (const Keep& k : keep) *mem(k.addr) |= k.bits;
          if (now() == t) {  // no game step for 40 s: the game hangs (or sits in a screen without steps)
            if (std::chrono::steady_clock::now() - alive > std::chrono::seconds(40)) {
              std::fprintf(bot.log(), "NO GAME STEP for 40 s\n");
              break;
            }
            std::this_thread::sleep_for(std::chrono::microseconds(500));
            continue;
          }
          t = now(); ++i;
          alive = std::chrono::steady_clock::now();
          rex::cvar::SetFlagByName("kb_test_mask", std::to_string(bot.Step(every, weak) | (i % 8 < 4 ? p2 & ~0x200u : p2) << 16));
          if (const uint32_t due = msxx_ghost_due(); due && (due >> 31 || due % 4 == 0)) DumpGuestOutputTo(runtime(), a + (due >> 31 ? "_f" : "_g") + std::to_string(due & 0x7FFFFFFF) + ".png");
          if (bot.mission() > last && bot.mission() < 20) break;
        }
        rex::cvar::SetFlagByName("kb_test_mask", "0");
      } else if (cmd == "p2") {  // p2 <hex mask> : what player 2 holds while the bot plays player 1 (X, fire: on and off)
        p2 = uint32_t(std::stoul(a, nullptr, 16)) & 0x7FFF;
      } else if (cmd == "keep") {  // keep <hex guest address> <bits>
        keep.push_back({uint32_t(std::stoul(a, nullptr, 16)), uint8_t(ms)});
      } else if (cmd == "weak") {  // weak 0 : every living object (255 slots of 196 bytes) has 1 health left
        for (uint32_t i = 0; i < 255; ++i) {
          auto* hp = reinterpret_cast<uint16_t*>(mem(0x82D7D6A0 + i * 196 + 140));
          if (const int16_t v = int16_t(__builtin_bswap16(*hp)); v > 1) *hp = __builtin_bswap16(1);
        }
      } else if (cmd == "fell") {  // fell <handler> : what has this handler is beaten, by the game's own mark
        const uint32_t from = uint32_t(std::stoul(a, nullptr, 16));
        for (uint32_t i = 0; i < 255; ++i) {
          auto* o = mem(0x82D7D6A0 + i * 196);
          const uint32_t handler = __builtin_bswap32(*reinterpret_cast<uint32_t*>(o + 8));
          const int16_t hp = int16_t(o[140] << 8 | o[141]);
          if (handler != from || hp <= 0) continue;
          REXLOG_INFO("test: beaten {:08X} hp {} bits {:02X}", handler, hp, o[37]);
          o[140] = o[141] = 0;
          o[37] |= 0x80;
        }
      } else if (cmd == "shot") {
        REXLOG_INFO("test: shot {} -> {}", a, DumpGuestOutputTo(runtime(), a));
      } else if (cmd == "perf") {
        rex::perf::SetCsvLogPath(a == "off" ? std::string() : a);
      } else if (cmd == "heap") {
        REXLOG_INFO("test: heap intact = {}", HeapValidate(GetProcessHeap(), 0, nullptr) != 0);
      } else if (cmd == "dump") {  // dump <hex guest address> <bytes> <file>
        std::string file;
        line >> file;
        if (auto* ks = rex::system::kernel_state()) {
          std::ofstream(file, std::ios::binary)
              .write(reinterpret_cast<const char*>(ks->memory()->virtual_membase()) +
                         std::stoull(a, nullptr, 16), ms);
        }
      } else if (cmd == "poke") {  // poke <hex guest address> <byte value>
        if (auto* ks = rex::system::kernel_state()) {
          ks->memory()->virtual_membase()[std::stoull(a, nullptr, 16)] = static_cast<uint8_t>(ms);
        }
      } else if (cmd == "quit") {
        ctx.CallInUIThreadDeferred(close);
        return;
      }
    }
  }).detach();
}
}  // namespace metalslugxx
