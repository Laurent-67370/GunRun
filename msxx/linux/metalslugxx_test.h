// The tests' control file is not in the Linux game (the other metalslugxx_test.h is Windows'). What is here is the
// package's own check (check/xx.sh): MSXX_CHECK_KEYS=<file: steps, buttons in hex> and MSXX_CHECK_OUT=<file> play those
// buttons step by step, write camera, clock, score and places of every step, and end the game. Code 0 = played to the end,
// 3 = the mission never began or never ended. Without both nothing happens.
#pragma once
#include <unistd.h>

#include <chrono>
#include <cstdlib>
#include <functional>
#include <string>
#include <thread>

#include <rex/cvar.h>
#include <rex/runtime.h>
#include <rex/system/kernel_state.h>
#include <rex/ui/windowed_app_context.h>
#include "metalslugxx_shade.h"

void msxx_script(const std::string& keys, const std::string& out);
bool msxx_script_done();

namespace metalslugxx {
inline void StartTestControl(std::function<rex::Runtime*()>, rex::ui::WindowedAppContext&, std::function<void()>) {
  const char *keys = std::getenv("MSXX_CHECK_KEYS"), *out = std::getenv("MSXX_CHECK_OUT");
  if (!keys || !*keys || !out || !*out) return;
  std::thread([keys = std::string(keys), out = std::string(out)] {
    using namespace std::chrono_literals;
    const auto begin = std::chrono::steady_clock::now();
    const auto since = [&] { return std::chrono::steady_clock::now() - begin; };
    rex::cvar::SetFlagByName("kb_test_mask", "0");
    std::this_thread::sleep_for(8s);  // the memory is there, the title is up
    msxx_script(keys, out);           // waits for the mission's clock by itself
    const uint8_t* clock = rex::system::kernel_state()->memory()->virtual_membase() + 0x82D744AAu;
    auto press = begin + 13s;  // Start for a moment: the character select's first one; again only if nothing came of it
    for (bool began = false; !msxx_script_done(); std::this_thread::sleep_for(20ms)) {
      began = began || *clock == 0x58;
      if (const auto now = std::chrono::steady_clock::now(); !began && now >= press) {
        rex::cvar::SetFlagByName("kb_test_mask", "512");
        std::this_thread::sleep_for(300ms);
        rex::cvar::SetFlagByName("kb_test_mask", "0");
        press = now + 18s;
      }
      if (since() > (began ? 300s : 68s)) _exit(3);
    }
    _exit(0);  // (the record is closed)
  }).detach();
}
}  // namespace metalslugxx
