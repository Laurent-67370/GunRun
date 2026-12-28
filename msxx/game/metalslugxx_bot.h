// Test runs only (command "bot" in MSXX_CTL): plays by itself and writes down what a wide picture can get wrong.
//   bot <file prefix> <game frames> <picture every n frames> [last mission, from 0] [weak after n still frames]
#pragma once
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>

#include <rex/chrono/clock.h>
#include <rex/cvar.h>

#include "metalslugxx_screenshot.h"

uint32_t msxx_wide_map(uint32_t* loads);

namespace metalslugxx {
class Bot {
 public:
  Bot(uint8_t* base, rex::Runtime* rt, std::string prefix) : m_(base), rt_(rt), p_(std::move(prefix)) {
    log_ = std::fopen((p_ + ".txt").c_str(), "w");
    std::ifstream f("paths.txt");  // scripts/paths.py: each map's camera path in the game's order
    for (std::string l; std::getline(f, l);) {
      std::istringstream s(l);
      int map, m, a, x, y; char c;
      s >> map >> m >> a;
      auto& v = paths_[map];
      v.clear();
      index_[map] = a;
      while (s >> x >> c >> y) v.push_back({x, y});
    }
  }
  ~Bot() {
    if (!log_) return;
    std::fprintf(log_, "shots of player 1: screen x %d..%d, highest y %d; player screen x %d..%d\n", lo_, hi_, up_, plo_, phi_);
    for (auto& [k, v] : born_) std::fprintf(log_, "born beside: m%d map%d handler %08X hp>1 %d, %d times, first x %d y %d frame %d\n",
                                            int(k >> 40), int(k >> 32) & 255, uint32_t(k), v.hp, v.n, v.x, v.y, v.f);
    for (auto& [k, v] : gone_) std::fprintf(log_, "gone beside: m%d map%d handler %08X hp>1 %d, %d times, first x %d y %d frame %d\n",
                                            int(k >> 40), int(k >> 32) & 255, uint32_t(k), v.hp, v.n, v.x, v.y, v.f);
    std::fclose(log_);
  }
  // One game frame; returns the buttons to hold.
  uint32_t Step(int every, int weak) {
    ++f_;
    const int mission = m_[0x82D29B77], area = int(msxx_wide_map(&loads_));
    const int cx = S16(0x82D74750), cy = S16(0x82D74754);
    if (mission != mis_ || area != area_ || loads_ != seen_) {
      seen_ = loads_; at_ = -1;
      std::fprintf(log_, "frame %d mission %d map %d camera %d,%d after %d still\n", f_, mission, area, cx, cy, still_);
      std::fflush(log_);
      mis_ = mission; area_ = area; ax_ = cx; ay_ = cy; still_ = 0; settle_ = 60;
    }
    if (settle_) --settle_;
    int dx = 1, dy = 0;  // where the path leads from here
    bool moved = std::abs(cx - ax_) + std::abs(cy - ay_) > 6;
    if (auto it = paths_.find(area); it != paths_.end() && !it->second.empty() && !settle_) {
      const auto& v = it->second;
      const int n = int(v.size()), from = at_ < 0 ? 0 : std::max(0, at_ - 2), to = at_ < 0 ? n : std::min(n, at_ + 12);
      int best = 1 << 30, b = std::max(at_, 0);
      for (int i = from; i < to; ++i) {
        const int d = std::abs(v[i].first - cx) + std::abs(v[i].second - cy);
        if (d < best) best = d, b = i;
      }
      moved = b > at_ || best > 60;
      if (b > at_) at_ = b;
      const int next = std::min(n - 1, at_ + 2);
      dx = v[next].first - cx; dy = v[next].second - cy;
      if (best > 400) dx = 100, dy = 0;  // not on the known path: to the right
      if (at_ >= n - 3) { dx = v[n - 1].first - v[std::max(0, n - 6)].first; dy = v[n - 1].second - v[std::max(0, n - 6)].second; }
    }
    if (moved) {
      if (still_ > 300) { std::fprintf(log_, "  held %d frames at camera %d,%d (m%d a%d)\n", still_, ax_, ay_, mission, area); std::fflush(log_); }
      ax_ = cx; ay_ = cy; still_ = 0;
    } else ++still_;
    const uint32_t pose = R32(kPlayer + 0x88);
    const int px = pose ? S16(pose + 0x18) - cx : 160, py = pose ? cy - S16(pose + 0x1C) + 240 : 200;
    if (!settle_ && px > -60 && px < 380) { plo_ = std::min(plo_, px); phi_ = std::max(phi_, px); }
    stuck_ = std::abs(px + cx - lastx_) < 1 ? stuck_ + 1 : 0;
    lastx_ = px + cx;
    // Test help: not every climb can be found by trying, so lift (or lower) the player after a while.
    if (pose && area != 38 && still_ > 200 && !settle_ && still_ % 300 < 60 && (std::abs(dy) > std::abs(dx) || stuck_ > 30)) {
      const int32_t y = int32_t(R32(pose + 0x1C)) + (dy < -8 && std::abs(dy) > std::abs(dx) ? -4 : 5) * 65536;
      const uint32_t v = __builtin_bswap32(uint32_t(y));
      std::memcpy(m_ + pose + 0x1C, &v, 4);
      ++lift_;
    }
    if (area != inmap_) inmap_ = area, same_ = 0;
    ++same_;  // long in one map while the camera keeps moving (a boss on a moving lift): shoot up now and then, weaken
    int bx = 9999, by = 0, seen = 0, device = 9999;
    for (int i = 0; i < 255; ++i) {
      const uint32_t o = kSlots + i * 196, h = R32(o + 8), q = R32(o + 0x88);
      const bool used = h != 0x822060D8 && h && q;
      Slot& s = slot_[i];
      if (!used || h != s.h) {
        if (s.age > 2 && !used && !settle_ && Beside(s.x, s.y)) Count(gone_, s);
        if (!used) { s = Slot{}; continue; }
        if (!s.h) s.age = 0;
        s.h = h;
      }
      ++s.age;
      s.x = S16(q + 0x18) - cx; s.y = cy - S16(q + 0x1C) + 240; s.hp = S16(o + 0x8C);
      if ((h == 0x82292A70 || h == 0x82293680) && s.age > 1) { lo_ = std::min(lo_, s.x); hi_ = std::max(hi_, s.x); up_ = std::min(up_, s.y); }
      if (s.age == 2 && !settle_ && Beside(s.x, s.y) && Count(born_, s)) want_ = p_ + "_born_" + Hex(h) + ".png";
      if (s.hp > 0 && s.x > 0 && s.x < 320 && s.y > 0 && s.y < 250) {
        ++seen;
        if (s.hp > 30000) device = s.x;  // lifts, switches: cannot be destroyed
        if (std::abs(s.x - px) < std::abs(bx - px)) bx = s.x, by = s.y;
      }
      if ((still_ > weak || same_ > 2400) && f_ % 20 == 0 && s.hp > 1) W16(o + 0x8C, 1);
    }
    if (still_ == 900 || still_ == 2700) {
      std::fprintf(log_, "  still %d frames: camera %d,%d player %d,%d, living on screen %d, nearest %d,%d, path %d to %d,%d, lifted %d\n", still_, cx, cy, px, py, seen, bx, by, at_, dx, dy, lift_);
      for (int i = 0; i < 255; ++i) if (slot_[i].hp > 0) std::fprintf(log_, "    %08X hp %d at %d,%d\n", slot_[i].h, slot_[i].hp, slot_[i].x, slot_[i].y);
      std::fflush(log_);
      want_ = p_ + "_still_m" + std::to_string(mission + 1) + "map" + std::to_string(area) + "_" + std::to_string(f_) + ".png";
    }
    if ((still_ == 4200 || same_ == 6500) && area != 38) {  // not found out by trying: noted, and on to the next area by the test's jump
      std::fprintf(log_, "GIVE UP: map %d at camera %d,%d, player %d,%d; jump to the next area\n", area, cx, cy, px, py);
      std::fflush(log_);
      m_[0x82D744AE] = uint8_t(index_[area] + 1);
    }
    if (every && f_ % every == 0) want_ = p_ + "_" + Num(f_) + "_m" + std::to_string(mission + 1) + "map" + std::to_string(area) + "_" + std::to_string(cx) + "_" + std::to_string(cy) + ".png";
    if (!want_.empty()) { if (rt_) DumpGuestOutputTo(rt_, want_, 3); want_.clear(); }
    // ---- buttons: 1 up 2 down 4 left 8 right 100 fire 200 jump 400 grenade
    const uint32_t fire = f_ % 4 < 2 ? 0x100 : 0, bomb = f_ % 40 < 2 ? 0x400 : 0;
    const uint32_t jump = f_ % 34 < 8 ? 0x200 : 0;
    const uint32_t to = bx == 9999 ? 8 : bx > px ? 8 : 4;
    const uint32_t F = std::abs(dx) < 6 ? (f_ % 160 < 80 ? 8 : 4) : dx > 0 ? 8 : 4, B = F ^ 12;
    const uint32_t up = dy > 20 && std::abs(dy) > std::abs(dx) ? 1 | jump : 0;
    const uint32_t down = dy < -20 && std::abs(dy) > std::abs(dx) ? (f_ % 40 < 4 ? 2 : f_ % 40 < 10 ? 0x202 : 0) : 0;
    if (area == 38) {  // the last boss: rocks in lava, 86 px apart; the ending gets no buttons
      if (!pose) return 0;
      const int wx = px + cx, i = (wx - 721 + 43 + 86 * 20) / 86 - 20;
      const bool air = std::abs(py - lasty_) > 0;
      lasty_ = py;
      if (cx > far_ + 4) far_ = cx, since_ = 0;
      ++since_;
      if (cx < 600) return F | fire | (stuck_ > 8 ? jump : 0);
      const int rock = 721 + 86 * i, home = 893;  // the rock left of the boss, whose body stands (and at last lies) at about 996
      const int next = rock + (since_ < 400 && rock < home ? 86 : rock > home ? -86 : rock < home ? 86 : 0);
      if (since_ % 600 == 599) {
        std::fprintf(log_, "  boss at camera %d, player %d,%d\n", cx, px, py);
        for (int k = 0; k < 255; ++k) if (slot_[k].h && slot_[k].hp) std::fprintf(log_, "    %08X hp %d at %d,%d\n", slot_[k].h, slot_[k].hp, slot_[k].x, slot_[k].y);
        std::fflush(log_);
      }
      if (air && goal_ == rock && next == rock) return fire | (f_ % 8 < 4 ? (f_ % 240 < 180 ? 8 : 4) : 0);
      if (air) { if (goal_ < wx - 6) return 4 | fire; return (goal_ > wx + 6 ? 8 : 0) | fire; }
      goal_ = next;
      if (next == rock) {  // no farther: stand and shoot
        if (std::abs(wx - rock) > 14) return wx < rock ? 8 : 4;
        const int t = f_ % 240;
        if (t < 60) return 1 | fire;
        return (t % 60 < 3 ? (t < 180 ? 8 : 4) : t % 60 < 12 ? 0x200 : 0) | fire | bomb;
      }
      if (next < rock) return wx > rock - 12 ? 4 | fire : 4 | (f_ % 6 < 3 ? 0x200 : 0) | fire;
      return wx < rock + 12 ? 8 | fire : 8 | (f_ % 6 < 3 ? 0x200 : 0) | fire;
    }
    if (same_ > 1200 && f_ / 90 % 3 == 1) return (f_ % 60 < 20 ? to : 0) | 1 | fire;
    if (still_ < 60) return F | fire | bomb | up | down | (stuck_ > 8 ? jump : 0);
    if (device != 9999 && still_ / 400 % 2) {  // stand beside it, face it, shoot
      const int gap = device - px;
      if (std::abs(gap) > 34) return gap > 0 ? 8 | fire | (stuck_ > 8 ? jump : 0) : 4 | fire | (stuck_ > 8 ? jump : 0);
      return f_ % 50 == 0 ? (gap > 0 ? 8 : 4) : fire;
    }
    const int t = (still_ - 60) % 1080;
    switch (t / 90) {
      case 0: return (std::abs(bx - px) > 50 ? to : 0) | (by < py - 50 && std::abs(bx - px) < 40 ? 1 : 0) | fire | bomb;
      case 1: return F | jump | fire;
      case 2: return (f_ % 60 < 20 ? to : 0) | 1 | fire;
      case 3: return t % 45 < 4 ? 2 : t % 45 < 10 ? 0x202 : t % 45 < 30 ? 2 | fire : to | fire;
      case 4: return B | fire;
      case 5: return B | jump | fire;
      case 6: return F | fire | down | (f_ % 12 < 2 ? 0x400 : 0);
      case 7: return F | jump | fire;
      case 8: return 1 | (t % 30 < 6 ? 0x200 : 0);
      case 9: return F | fire;
      case 10: return to | jump | fire;
      default: return F | (stuck_ > 8 ? jump : 0) | fire;
    }
  }
  void Protect() {  // the game's own "no damage" bits, both players, and the lives
    for (uint32_t r : {kPlayer, kPlayer + 0xC8}) {
      const uint32_t s = R32(r + 0xC0);
      if (s < 0x82000000 || s > 0x83000000) continue;
      m_[r + 0x25] |= 0x40;
      m_[s + 0x3B] |= 1;
    }
    m_[0x82CF1CF7] |= 3;
  }
  int mission() const { return mis_; }
  int still() const { return still_; }
  FILE* log() { return log_; }

 private:
  static constexpr uint32_t kPlayer = 0x82BD3E58, kSlots = 0x82D7D6A0;
  struct Slot { uint32_t h = 0; int age = 0, x = 0, y = 0, hp = 0; };
  struct Seen { int n = 0, x = 0, y = 0, f = 0, hp = 0; };
  static bool Beside(int x, int y) { return ((x > -54 && x < 0) || (x > 320 && x < 374)) && y > 0 && y < 240; }
  bool Count(std::map<uint64_t, Seen>& to, const Slot& s) {
    Seen& e = to[uint64_t(mis_) << 40 | uint64_t(area_) << 32 | s.h];
    if (s.hp > 1) e.hp = 1;
    if (e.n++) return false;
    e.x = s.x; e.y = s.y; e.f = f_;
    return true;
  }
  static std::string Hex(uint32_t v) { char b[9]; std::snprintf(b, 9, "%08X", v); return b; }
  static std::string Num(int v) { char b[12]; std::snprintf(b, 12, "%06d", v); return b; }
  uint32_t R32(uint32_t a) const { uint32_t v; std::memcpy(&v, m_ + a, 4); return __builtin_bswap32(v); }
  int S16(uint32_t a) const { return int16_t(m_[a] << 8 | m_[a + 1]); }
  void W16(uint32_t a, int v) { m_[a] = uint8_t(v >> 8); m_[a + 1] = uint8_t(v); }
  uint8_t* m_;
  rex::Runtime* rt_;
  std::string p_, want_;
  FILE* log_ = nullptr;
  int f_ = 0, mis_ = -1, area_ = -1, ax_ = 0, ay_ = 0, still_ = 0, settle_ = 60, stuck_ = 0, lastx_ = 0;
  int lo_ = 9999, hi_ = -9999, up_ = 9999, plo_ = 9999, phi_ = -9999;
  uint32_t loads_ = 0, seen_ = 0;
  int lasty_ = 0, far_ = 0, since_ = 0, goal_ = 0;
  int at_ = -1, lift_ = 0, inmap_ = -1, same_ = 0;
  std::map<int, std::vector<std::pair<int, int>>> paths_;
  std::map<int, int> index_;
  Slot slot_[255];
  std::map<uint64_t, Seen> born_, gone_;
};
}  // namespace metalslugxx
