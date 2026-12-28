// What the game takes away because it went past the edge of the ORIGINAL screen goes on in the added strip until it has left the
// wide picture. (Included by metalslugxx_hooks.cpp; it uses the record of drawn sprites the 60fps pictures are made from.)
//
// Drawing only: the object is gone for the game at its own moment. Its last sprites are handed to the game's own sprite list
// again, at the end of each step's list, moved on by the object's last own speed; the scroll comes from the camera. When they no
// longer get farther away (the camera stops or turns) they fade out. Only what the game's own off-screen tests turned down
// counts: what was killed, picked up or finished never passes there on its way. The game's memory is read, never written, apart
// from the sprite list, which is made anew at every step.
bool msxx_wide();
int msxx_wide_reach();
namespace {
constexpr int kStill = 3, kFade = 5, kLife = 40, kPast = 8;  // steps (30 a second) without getting farther; of the fade; at most; kept places
struct GhostOp { CapturedOp op; int lo = 9999, hi = -9999; uint32_t pass = 0; };
struct Trail {  // one living object
  uint32_t walk = 0, step = 0, born = 0;
  std::vector<GhostOp> ops;
  uint32_t n = 0, at[kPast] = {};
  int32_t x[kPast] = {}, y[kPast] = {};
  int hp = 0;
  bool attacks = false;           // asked for something to hit
  uint32_t out = 0, outBy = 0;    // the walk in which an off-screen test turned it down, and who asked
  uint32_t owner = 0;
  uint32_t first = 0;             // the walk it was first drawn in
  uint8_t type = 0;
  bool inside = false;            // it has been in the original picture: the player saw it
};
struct Ghost {
  std::vector<GhostOp> ops;
  uint32_t walk = 0, step = 0;    // when it was last drawn by the game; its step function
  uint8_t type = 0;
  int64_t vx = 0, vy = 0;
  int cam[2] = {}, side = 0, best = 0, still = 0, going = 0;
};
std::unordered_map<uint32_t, Trail> g_trails;
std::vector<Ghost> g_ghosts;
std::FILE* g_ghost_log = nullptr;
std::atomic<uint32_t> g_ghost_due{0};  // test: a picture of this walk is wanted

int Seen() { return msxx_wide_reach() - 3; }  // px of the added strip that show at each side
uint32_t ListManager() { return GuestR32(0x82D7B13Cu); }
}  // namespace

bool msxx_wide();
bool GhostOn() { return (REXCVAR_GET(leftovers) || g_ghost_log) && msxx_wide() && msxx_wide_reach() > 0 && !GuestR32(0x82D30330u); }  // (not in the attract demos)

// A sprite of the object being drawn went into g_capture_accum.
void GhostCapture() {
  if (!GhostOn() || !g_emit_obj) return;
  Trail& t = g_trails[g_emit_obj];
  const uint32_t born = g_born[g_emit_obj];
  if (t.born != born) t = Trail{}, t.born = born, t.first = g_walk;
  if (t.walk != g_walk) {
    if (t.walk + 1 != g_walk) t.n = 0;
    t.walk = g_walk;
    t.ops.clear();
    t.step = GuestR32(g_emit_obj + 8u);
    t.type = GuestR8(g_emit_obj + 0x40u);
    t.hp = GuestR16(g_emit_obj + 0x8Cu);
    const auto o = g_owner.find(g_emit_obj);
    t.owner = o == g_owner.end() ? 0 : o->second;
    if (const uint32_t pose = GuestR32(g_emit_obj + 0x88u)) {
      const uint32_t k = t.n++ % kPast;
      t.x[k] = int32_t(GuestR32(pose + 0x18u));
      t.y[k] = int32_t(GuestR32(pose + 0x1Cu));
      t.at[k] = g_walk;
    }
  }
  if (t.ops.size() < 48 && !g_capture_accum.back().hudFixed) t.ops.push_back({g_capture_accum.back(), 9999, -9999, uint32_t(uint16_t(GuestR16(ListManager() + 0x6406u)))});
}
// The game has worked out the color and the transparency of that sprite: they are kept with it.
void GhostColors() {
  if (!GhostOn() || g_active_producer_capture_idx >= g_capture_accum.size()) return;
  const auto t = g_trails.find(g_emit_obj);
  if (t == g_trails.end() || t->second.ops.empty() || t->second.walk != g_walk) return;
  CapturedOp& kept = t->second.ops.back().op;
  const CapturedOp& op = g_capture_accum[g_active_producer_capture_idx];
  if (kept.a[1] != op.a[1]) return;
  kept.entryVisualCount = op.entryVisualCount;
  std::copy(std::begin(op.entryPackedParams), std::end(op.entryPackedParams), kept.entryPackedParams);
  std::copy(std::begin(op.entryLayerAlpha), std::end(op.entryLayerAlpha), kept.entryLayerAlpha);
}
// The left and right end of the sprite just captured (1/4096 px, 0 = the original left edge).
void msxx_ghost_bounds(double lo, double hi) {
  if (g_replaying || !g_in_sprite || !GhostOn()) return;
  const auto t = g_trails.find(g_emit_obj);
  if (t == g_trails.end() || t->second.ops.empty() || t->second.walk != g_walk) return;
  GhostOp& o = t->second.ops.back();
  o.lo = std::min(o.lo, int(std::floor(lo / 4096)));
  o.hi = std::max(o.hi, int(std::ceil(hi / 4096)));
  if (o.hi > 8 && o.lo < 312) t->second.inside = true;
}
void msxx_ghost_out(uint32_t object, uint32_t by) {  // one of the game's two off-screen tests said: gone
  if (!GhostOn()) return;
  const auto t = g_trails.find(object);
  if (t != g_trails.end()) t->second.out = g_walk, t->second.outBy = by;
}
void msxx_ghost_attack(uint32_t object) {
  if (!GhostOn()) return;
  const auto t = g_trails.find(object);
  if (t != g_trails.end()) t->second.attacks = true;
}
static void Camera(int32_t (&c)[2]) {
  c[0] = g_walk_cam_set ? g_walk_cam[0] : int32_t(GuestR32(kCameraX));
  c[1] = g_walk_cam_set ? g_walk_cam[1] : int32_t(GuestR32(kCameraY));
}
static bool TurnedDown(const Trail& t) { return t.out && t.out + 1 >= g_walk; }

// The object's memory is given back.
void GhostFreed(uint32_t object) {
  if (!GhostOn()) return;
  const auto at = g_trails.find(object);
  if (at == g_trails.end()) return;
  Trail t = std::move(at->second);
  g_trails.erase(at);
  if (t.walk + 2 < g_walk || !t.walk) return;
  int lo = 9999, hi = -9999;
  std::erase_if(t.ops, [](const GhostOp& o) { return o.lo > o.hi; });
  for (const GhostOp& o : t.ops) lo = std::min(lo, o.lo), hi = std::max(hi, o.hi);
  const int seen = Seen(), side = hi <= 8 ? -1 : lo >= 312 ? 1 : 0;
  const bool visible = !t.ops.empty() && hi > -seen && lo < 320 + seen;
  bool out = TurnedDown(t);
  uint32_t by = t.outBy;
  for (uint32_t up = t.owner, n = 0; !out && up && n < 4; ++n) {  // a part goes with what it belongs to
    const auto o = g_trails.find(up);
    if (o == g_trails.end()) break;
    out = TurnedDown(o->second), by = o->second.outBy, up = o->second.owner;
  }
  double vx = 0, vy = 0;
  if (t.n >= 2) {
    const uint32_t last = (t.n - 1) % kPast, first = t.n <= kPast ? 0 : t.n % kPast;
    const int steps = int(t.at[last] - t.at[first]);
    if (steps > 0) vx = double(t.x[last] - t.x[first]) / steps, vy = double(t.y[last] - t.y[first]) / steps;
  }
  if (g_ghost_log) {
    int32_t c[2]; Camera(c);
    std::fprintf(g_ghost_log, "D %u m%u a%u obj %08X step %08X type %u hp %d x %d %d ops %zu drawn %d out %d by %08X attacks %d in %d side %d vis %d v %.2f %.2f cam %d %d\n", g_walk,
                 GuestR8(0x82D29B77u), GuestR8(0x82D744AEu), object, t.step, GuestR8(object + 0x40u), t.hp, lo, hi, t.ops.size(), int(g_walk - t.walk), out, by, t.attacks, t.inside,
                 side, visible, vx / 65536, vy / 65536, c[0] >> 16, (c[0] - g_walk_cam_before[0]) >> 12);
    std::fflush(g_ghost_log);
  }
  if (!REXCVAR_GET(leftovers) || !visible || !side || !out || t.attacks || !t.inside) return;
  Ghost g;
  g.ops = std::move(t.ops);
  g.walk = t.walk;
  g.step = t.step;
  g.type = t.type;
  g.side = side;
  g.vx = side < 0 ? std::min(0.0, vx) : std::max(0.0, vx);  // never towards the picture
  g.vy = vy;
  const bool now = t.walk == g_walk;
  g.cam[0] = now ? g_walk_cam[0] : g_walk_cam_before[0];
  g.cam[1] = now ? g_walk_cam[1] : g_walk_cam_before[1];
  if (g_ghosts.size() < 32) g_ghosts.push_back(std::move(g));
}
void GhostForget() {
  g_ghosts.clear();
  g_trails.clear();
}

// Tests: "script <keys file> <record>": the keys are a function of the game's own steps, set and recorded on the game's thread.
// The file: "<steps> <hex keys>" a line. It begins when the mission's clock shows 58. Record: every step, all objects, a sum over their memory.
std::function<uint32_t()> msxx_script_bot;  // instead of a keys file: the bot, once a step
static std::string g_script_file, g_script_out;
static std::atomic<bool> g_script_ready{false}, g_script_done{false};
void msxx_script(const std::string& keys, const std::string& out) { g_script_file = keys; g_script_out = out; g_script_done = false; g_script_ready = true; }
bool msxx_script_done() { return g_script_done; }
static void Script() {
  static std::vector<std::pair<int, uint32_t>> keys;
  static std::FILE* out = nullptr;
  static int n = -1, line = 0, left = 0;
  if (g_script_ready.exchange(false)) {
    std::ifstream f(g_script_file);
    std::string a, b;
    keys.clear();
    if (msxx_script_bot) keys.push_back({std::stoi(g_script_file), 0});
    while (!msxx_script_bot && f >> a >> b) keys.push_back({std::stoi(a), uint32_t(std::stoul(b, nullptr, 16))});
    out = std::fopen(g_script_out.c_str(), "w");
    n = 0; line = 0; left = keys.empty() ? 0 : keys[0].first;
  }
  if (n < 0 || !out || (n == 0 && GuestR8(0x82D744AAu) != 0x58)) return;
  if (line >= int(keys.size())) {
    std::fclose(out); out = nullptr; n = -1;
    rex::cvar::SetFlagByName("kb_test_mask", "0");
    g_script_done = true;
    return;
  }
  GuestW8(0x82CF1CF7u, GuestR8(0x82CF1CF7u) | 3);  // lives
  uint64_t sum = 1469598103934665603ull;
  for (uint32_t i = 0; i < 255 * 196; i += 4) sum = (sum ^ GuestR32(0x82D7D6A0u + i)) * 1099511628211ull;
  std::fprintf(out, "%d sum %016llX m%u map %u cam %08X %08X time %02X score %08X P %08X %08X |", n, static_cast<unsigned long long>(sum), GuestR8(0x82D29B77u), GuestR8(0x82D744AEu),
               GuestR32(kCameraX), GuestR32(kCameraY), GuestR8(0x82D744AAu), GuestR32(0x82D74770u), GuestR32(GuestR32(0x82BD3E58u + 0x88u) + 0x18u), GuestR32(GuestR32(0x82BD3E58u + 0x88u) + 0x1Cu));
  for (uint32_t i = 0; i < 255; ++i) {
    const uint32_t o = 0x82D7D6A0u + i * 196, h = GuestR32(o + 8), q = GuestR32(o + 0x88u);
    if (h && h != 0x822060D8u && q >= 0x82000000u && q < 0x84000000u)
      std::fprintf(out, " %u:%08X %08X %08X %u", i, h, GuestR32(q + 0x18u), GuestR32(q + 0x1Cu), uint32_t(uint16_t(GuestR16(o + 0x8Cu))));
  }
  std::fputc('\n', out);
  rex::cvar::SetFlagByName("kb_test_mask", std::to_string(msxx_script_bot ? msxx_script_bot() : keys[line].second));
  if (--left <= 0 && ++line < int(keys.size())) left = keys[line].first;
  ++n;
}
// Test, with the kept pictures off: what of the game's memory changes in the same time although nothing is done here.
static void Control() {
  if (!g_ghost_log || REXCVAR_GET(leftovers) || g_walk % 5) return;
  std::vector<uint8_t> before(GuestBase() + 0x82BD0000u, GuestBase() + 0x82DE0000u);
  const auto end = std::chrono::steady_clock::now() + std::chrono::microseconds(300);
  while (std::chrono::steady_clock::now() < end) {}
  for (uint32_t i = 0; i < before.size(); i += 4)
    if (std::memcmp(&before[i], GuestBase() + 0x82BD0000u + i, 4)) std::fprintf(g_ghost_log, "C %u %08X\n", g_walk, 0x82BD0000u + i);
}

// One more sprite for this step's list, and for the 60fps picture after it.
static void DrawAgain(uint32_t manager, const CapturedOp& op, uint32_t pass) {
  CapturedOp seal{};
  seal.kind = CapturedOp::Kind::Seal;
  seal.a[0] = pass;
  if (uint16_t(GuestR16(manager + 0x6406u)) != pass) {
    msxx_fps_replay_op(seal);
    if (FpsActive()) g_capture_accum.push_back(seal);
  }
  msxx_fps_replay_with_captured_state(op, [&] {
    msxx_fps_call_insert_sprite(op, op.a[0], op.a[1], op.a[2], op.a[3], op.a[4], op.a[5], op.a[6] & 0xFFu, (op.a[6] >> 8) & 0xFFu);
  });
  if (FpsActive()) g_capture_accum.push_back(op);
}

// The spray on the floating rocks of the waterfall (Mission 4): the game starts it when the rock is just past its own edges, well
// inside the added strips. Until then drops of our own fall there, thrown as the game throws its own but with our own chance
// numbers; the ones in the air live out when the game's begin.
struct SprayRock { uint8_t map; int16_t x, y; bool small; };  // sorted by map and place
constexpr SprayRock kSprayRocks[] = {
    {13, 903, 338, false}, {13, 954, 333, false}, {13, 1020, 316, false}, {13, 1077, 316, false}, {13, 1160, 236, false}, {13, 1222, 236, false},
    {13, 1270, 310, false}, {13, 1327, 307, false}, {13, 1476, 210, false}, {13, 1531, 217, false}, {13, 1584, 284, false}, {13, 1628, 283, false},
    {13, 1772, 215, false}, {13, 1825, 215, false}, {13, 1838, 306, true}, {14, 394, 612, false}, {14, 438, 612, false}, {14, 670, 935, false},
    {14, 709, 932, false}, {14, 737, 371, false}, {14, 749, 597, false}, {14, 794, 597, false}, {14, 841, 341, false}, {14, 848, 883, false},
    {14, 888, 883, false}, {14, 897, 347, false}, {14, 940, 628, false}, {14, 983, 628, false}, {14, 1079, 339, false}, {14, 1130, 349, false},
    {14, 1185, 862, false}};
static uint32_t g_spray_from[std::size(kSprayRocks)], g_spray_last[std::size(kSprayRocks)];  // the game's own: first and latest burst
static CapturedOp g_spray_drop;  // how the game draws a drop
static int g_spray_colors = -1;  // the number of its palette
// The game's palettes in use or kept for the next time (ms_grid_register_object_cell): 128 lists. Finds one by its number, or the number of a slot
static int PaletteFind(int number, int slot) {
  const uint32_t lists = GuestR32(0x82D7B120u);
  if (!lists) return -1;
  for (uint32_t i = slot < 0 ? number & 127 : 0; i < 128; ++i) {
    const uint32_t end = lists + 3076 + i * 16;
    int n = 0;
    for (uint32_t node = GuestR32(end + 4); node && node != end && n < 512; node = GuestR32(node + 4), ++n) {
      const uint32_t e = GuestR32(node + 8);
      if (!e || GuestR8(e + 7) & 0x41) continue;
      const int is = GuestR16(e + 2), at = GuestR16(node + 12) & 0xFF;
      if (slot < 0 ? is == number : at == slot) return slot < 0 ? at : is;
    }
    if (slot < 0) break;
  }
  return -1;
}
static void SprayBurst(uint32_t object) {
  if (!GhostOn()) return;
  uint32_t load;
  const uint32_t map = msxx_wide_map(&load), pose = GuestR32(object + 0x88u);
  if (map != 13 && map != 14) return;
  const int x = int16_t(GuestR16(pose + 0x18u)), y = int16_t(GuestR16(pose + 0x1Cu));
  for (size_t i = 0; i < std::size(kSprayRocks); ++i)
    if (kSprayRocks[i].map == map && kSprayRocks[i].x == x && kSprayRocks[i].y == y) {
      if (g_walk - g_spray_last[i] > 30) g_spray_from[i] = g_walk;
      g_spray_last[i] = g_walk;
    }
}
extern "C" REX_FUNC(__imp__sub_82351D30);
extern "C" REX_FUNC(sub_82351D30) { SprayBurst(ctx.r3.u32); __imp__sub_82351D30(ctx, base); }
extern "C" REX_FUNC(__imp__sub_82351DC0);
extern "C" REX_FUNC(sub_82351DC0) { SprayBurst(ctx.r3.u32); __imp__sub_82351DC0(ctx, base); }

static void SprayWalk(uint32_t map, const int32_t (&c)[2], const int32_t (&b)[2]) {  // the camera now and one step ago
  if (map != 13 && map != 14) return;
  // Where its pictures lie in the sprite file of object kind 49 (loaded anew with every map), two steps each
  constexpr uint16_t kBig[] = {0x82E8, 0x8302, 0x8322, 0x8352, 0x8382, 0x83B2, 0x83E2, 0x8412};
  const uint32_t file = GuestR32(0x82DA9560u + 49 * 20 + 8);
  if (!g_spray_drop.frameValid)
    for (const auto& [object, t] : g_trails)
      if (t.walk == g_walk && t.type == 49 && t.step == 0x82350C90u && t.ops.size() == 1 && t.ops[0].op.a[0] == 0x4EFu && t.ops[0].op.a[1] == file + kBig[0]) {
        g_spray_colors = PaletteFind(0, t.ops[0].op.a[6] >> 8 & 0xFF);
        if (g_spray_colors >= 0) g_spray_drop = t.ops[0].op;
        break;
      }
  const uint32_t manager = ListManager();
  if (!g_spray_drop.frameValid || !manager || !file) return;
  const int colors = PaletteFind(g_spray_colors, -1);
  if (colors < 0) return;
  const int cx = c[0] >> 16, cy = c[1] >> 16, reach = Seen() + 60;
  g_replaying = true;
  for (size_t i = 0; i < std::size(kSprayRocks); ++i) {
    const SprayRock& rock = kSprayRocks[i];
    const int at = rock.x - cx, up = cy + 239 - rock.y;
    if (rock.map != map || at < -reach || at > 320 + reach || (at > 20 && at < 300) || up < -60 || up > 300) continue;
    const uint32_t every = rock.small ? 1 : 3, life = rock.small ? 19 : 15;
    for (uint32_t age = (g_walk + i) % every; age < life && age < g_walk; age += every) {
      const uint32_t born = g_walk - age;
      if (g_spray_last[i] && born >= g_spray_from[i] && born <= g_spray_last[i] + 21) continue;  // (the game's own)
      uint32_t chance = (born * 31 + uint32_t(i)) * 2654435761u;
      const auto r = [&] { chance = (chance ^ chance >> 15) * 0x2C1B3C6Du; return int32_t((chance >> 12) & 0xFFFF); };  // 0..1 in 16.16
      int64_t x = int64_t(rock.x) << 16, y = int64_t(rock.y) << 16, vx, vy;
      if (rock.small) vx = r() * 5 - 0x28000, vy = r() * 3 - 0x18000;
      else x += r() * 20 - 0xA0000, vx = r() * 4 - 0x20000, vy = r() * 2 + 0x30000;
      for (uint32_t k = 0; k <= age; ++k) vx = vx * 63897 >> 16, vy = (vy * 63897 >> 16) - 0x8000, x += vx, y += vy;
      const int sx = Floor16(x) - cx, sy = cy + 239 - Floor16(y);
      const int x0 = age ? Floor16(x - vx) - (b[0] >> 16) : sx, y0 = age ? (b[1] >> 16) + 239 - Floor16(y - vy) : sy;
      if (sx < 344 && sx > -40) continue;  // (nothing reaches into the original picture)
      CapturedOp op = g_spray_drop;
      const uint32_t cel = age / 2;
      op.a[6] = (op.a[6] & 0xFFu) | uint32_t(colors) << 8;
      op.a[0] = (rock.small ? 0x4E5u : 0x4EFu) + cel;
      op.a[1] = file + (rock.small ? 0x8248u + 16 * cel : kBig[cel]);
      op.a[2] = uint16_t(sx);
      op.a[3] = uint16_t(sy);
      op.midX = (sx + x0) >> 1;
      op.midY = (sy + y0) >> 1;
      op.hudFixed = false;
      op.resolvedLerpDX = sx - x0;
      op.resolvedLerpDY = sy - y0;
      op.entryVisualCount = kMaxCapturedEntryVisuals;
      std::fill(std::begin(op.entryPackedParams), std::end(op.entryPackedParams), 0xFFFFFFFFu);
      std::fill(std::begin(op.entryLayerAlpha), std::end(op.entryLayerAlpha), uint8_t(colors));
      DrawAgain(manager, op, 0);
    }
  }
  g_replaying = false;
}

// The step's list is complete: what stayed behind goes into it as well.
void GhostWalk() {
  static bool was = false;
  const bool on = GhostOn();
  if (on != was) was = on, GhostForget();
  if (!on) return;
  static uint32_t loads = 0;
  uint32_t load = 0;
  const uint32_t map = msxx_wide_map(&load);
  int32_t c[2];
  Camera(c);
  const int32_t* b = g_walk_cam_before;
  if (load != loads || std::abs(c[0] - b[0]) > kJump * 65536 || std::abs(c[1] - b[1]) > kJump * 65536) {  // another place
    loads = load;
    GhostForget();
  }
  // Test: the game's memory before and after; only the sprite list may differ.
  std::vector<uint8_t> before;
  if (g_ghost_log) before.assign(GuestBase() + 0x82BD0000u, GuestBase() + 0x82DE0000u);
  SprayWalk(map, c, g_walk_cam_before);
  if (g_walk % 256 == 0) std::erase_if(g_trails, [](const auto& t) { return t.second.walk + 2 < g_walk; });
  if (g_ghosts.empty()) return;
  const uint32_t manager = ListManager();
  if (!manager) return;
  g_replaying = true;
  for (Ghost& g : g_ghosts) {
    const int age = int(g_walk - g.walk);
    if (age <= 0) continue;  // (the game drew it in this very step)
    const auto place = [&](int64_t start, int64_t v, int64_t half) { return start + v * age - (half ? v / 2 : 0); };
    // how far it has gone on the screen
    const int moved = int((g.vx * age - (int64_t(c[0]) - g.cam[0])) >> 16) * g.side;
    if (moved > g.best) g.best = moved, g.still = 0; else ++g.still;
    bool left = false;
    // The real one is there again (the game made it anew): the kept picture goes at once.
    const int away = int((g.vx * age - (int64_t(c[0]) - g.cam[0])) >> 16);
    for (const auto& [object, t] : g_trails) {
      if (t.walk != g_walk || t.first <= g.walk || t.ops.empty() || g.going > kFade) continue;
      const CapturedOp &a = t.ops[0].op, &k = g.ops[0].op;
      if ((t.step == g.step || a.a[1] == k.a[1]) && std::abs(int16_t(a.a[2] & 0xFFFF) - int16_t(k.a[2] & 0xFFFF) - away) < 48 &&
          std::abs(int16_t(a.a[3] & 0xFFFF) - int16_t(k.a[3] & 0xFFFF)) < 48) {
        if (g_ghost_log) std::fprintf(g_ghost_log, "R %u step %08X again as %08X\n", g_walk, g.step, t.step);
        g.going = kFade;
        g.still = kStill;
        break;
      }
    }
    static const bool soon = std::getenv("MSXX_FADE");  // test: fades at once
    if (soon || g.going || g.still >= kStill || age > kLife || moved < -4) ++g.going;
    if (g.going <= kFade)
      for (GhostOp& o : g.ops) {
        const int sx = int16_t(o.op.a[2] & 0xFFFF), sy = int16_t(o.op.a[3] & 0xFFFF);
        const int64_t wx = int64_t(sx + Floor16(g.cam[0])) << 16, wy = int64_t(Floor16(g.cam[1]) - sy) << 16;
        const int x = Floor16(place(wx, g.vx, 0)) - Floor16(c[0]), y = Floor16(c[1]) - Floor16(place(wy, g.vy, 0));
        if (o.hi + x - sx <= -Seen() || o.lo + x - sx >= 320 + Seen()) continue;
        left = true;
        const int x0 = Floor16(place(wx, g.vx, 0) - g.vx) - Floor16(b[0]), y0 = Floor16(b[1]) - Floor16(place(wy, g.vy, 0) - g.vy);
        const int64_t mx = (int64_t(c[0]) + b[0]) >> 1, my = (int64_t(c[1]) + b[1]) >> 1;
        CapturedOp op = o.op;
        op.a[2] = (op.a[2] & 0xFFFF0000u) | uint16_t(x);
        op.a[3] = (op.a[3] & 0xFFFF0000u) | uint16_t(y);
        op.midX = Between(Floor16(place(wx, g.vx, 1)) - Floor16(mx), x0, x);
        op.midY = Between(Floor16(my) - Floor16(place(wy, g.vy, 1)), y0, y);
        op.hudFixed = false;
        op.resolvedLerpDX = x - x0;
        op.resolvedLerpDY = y - y0;
        if (g.going) {
          const int part = kFade + 1 - g.going;
          for (int i = 0; i < op.entryVisualCount; ++i) {  // the top five bits: how solid it is
            uint32_t& word = op.entryPackedParams[i];
            word = (word & 0x07FFFFFFu) | (word >> 27) * uint32_t(part) / (kFade + 1) << 27;
          }
        }
        DrawAgain(manager, op, o.pass);
      }
    if (g_ghost_log) std::fprintf(g_ghost_log, "G %u step %08X age %d moved %d still %d going %d %s\n", g_walk, g.step, age, moved, g.still, g.going, left ? "" : "end");
    if (!left) g.ops.clear();
  }
  g_replaying = false;
  if (!before.empty()) {
    static std::unordered_map<uint32_t, int> pages;
    for (uint32_t i = 0; i < before.size(); i += 4)
      if (std::memcmp(&before[i], GuestBase() + 0x82BD0000u + i, 4) && !pages[(0x82BD0000u + i) >> 8]++) std::fprintf(g_ghost_log, "W %08X changed (list %08X)\n", 0x82BD0000u + i, manager);
    const bool fading = std::any_of(g_ghosts.begin(), g_ghosts.end(), [](const Ghost& g) { return g.going > 0; });
    g_ghost_due = g_walk | (fading ? 0x80000000u : 0);
  }
  std::erase_if(g_ghosts, [](const Ghost& g) { return g.ops.empty(); });
}
void msxx_ghost_log(const char* file) {  // test: "ghostlog <file>" / "ghostlog off"
  if (g_ghost_log) std::fclose(g_ghost_log);
  g_ghost_log = std::strcmp(file, "off") ? std::fopen(file, "w") : nullptr;
}
uint32_t msxx_ghost_due() { return g_ghost_due.exchange(0); }
