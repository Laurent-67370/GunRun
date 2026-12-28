/* 1, 2 and X: Run-ahead, Early frame, One frame less, the speed and the input lag readout (slug_lag.h), by the rules of
 * 3, 4 and 5's engine (port/main.cpp; port/auto_ahead.h and port/early_frame.h are its own files, as they are).
 *
 * A frame ahead is the game run on with the controls as they are, its picture kept, and everything put back as it was.
 * What "everything" is: the variables of the board, the processors, the sound driver and the picture, side scenery and
 * its memories included, which tools/sections.py gathers in one stretch of memory (two: those with a first value and
 * those without); the sound chip's own words; the few variables the frame loop has (slug_lag_board's own); the training
 * tools' words. Nothing else is written by a frame (checked: SLUG_LAG_GUARD). */
#include "slug_lag12.h"
#include "slug_env.h"
#include "slug_qol12.h"
#include "slug_lag.h"
#include "slug_either.h"
#include "slug_qol_watch.h"
#include "auto_ahead.h"
#include "early_frame.h"
#include "slug_lag_menu.h"
#include "settings.h"
#include "slug_nc.h"
extern "C" {
#include <neogeorecomp/cpu.h>
}
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

extern "C" {
uint8_t *bus_wram(void);
extern int ng_screen_w;

const char *ng_slot_file(void);
int slug_train_option_get(const char *name);
int slug_train_fast(void);
int slug_train_stopped(void);
int slug_rapid_on(void); /* slug_qol12.cpp's */
void slug_train_amend(
    const ng_input_t *in);              /* The last frame was run again with these controls (Practice point's replay) */
int cap12_plays(void);                  /* slug_capture12.cpp: a run is being played: the controls are its own */
void qol_amend(void);                   /* slug_qol12.cpp: Controller rumble */
void cap12_amend(const ng_input_t *in); /* A run being recorded has them too */
#ifdef __APPLE__                        /* The linker names the ends itself: tools/mac.py */
extern char lag_data_lo[] __asm("section$start$__DATA$slugkeep"), lag_data_hi[] __asm("section$end$__DATA$slugkeep");
extern char lag_bss_lo[] __asm("section$start$__DATA$slugkeepb"), lag_bss_hi[] __asm("section$end$__DATA$slugkeepb");
#else
extern char lag_data_lo[], lag_data_hi[], lag_bss_lo[], lag_bss_hi[]; /* slug_keep_lo.c, slug_keep_hi.c */
#endif
int lag_speed_wanted;
}

namespace {
struct Options {
    std::vector<recomp::FeatureInfo> list;
    std::vector<int> values;
    std::filesystem::path path;

    Options() {
#define X(key, tab, title, words, ...)                                                                                 \
    list.push_back({#key, tab, title, words " Changes right away.", 0, {__VA_ARGS__}});
        SLUG_LAG(X)
#undef X
        for (recomp::FeatureInfo &feature : list) {
            if (feature.choices.size() == 2) feature.choices.clear(); /* off and on, kept as 3, 4 and 5 keep them */
        }
        list[SLUG_LAG_run_ahead].ids = {SLUG_RUN_AHEAD_IDS};
        list[SLUG_LAG_run_ahead].numbered = {SLUG_RUN_AHEAD_NUMBERS};
        const auto *own = SLUG_ENV("SLUG_FEATURES"), *player = SLUG_ENV("SLUG_SETTINGS");
        path = own && *own      ? std::filesystem::path(own)
            : player && *player ? std::filesystem::absolute(player).parent_path() / "settings.ini"
                                : std::filesystem::path();
        values.assign(list.size(), 0);
        if (!path.empty()) {
            recomp::Ini ini(path);
            ini.load();
            values = recomp::FeatureValues(ini, list);
        }
    }

    void Set(size_t at, int value) {
        if (value && slug::IsLagOption(list[at].name) && qol_fps60()) qol_fps60_set(0); /* either or: slug_either.h */
        values[at] = value;
        if (!path.empty()) {
            recomp::Ini ini(path);
            ini.load();
            recomp::SetFeature(ini, list, at, value);
            ini.save();
        }
    }
};

Options &Mine() {
    static Options options;
    return options;
}

int Value(int which) { return Mine().values[static_cast<size_t>(which)]; }

using Clock = std::chrono::steady_clock;

double Ms(Clock::time_point from, Clock::time_point to) {
    return std::chrono::duration<double, std::milli>(to - from).count();
}

/* ---- a moment of the game */
slug_lag_board board;

struct Moment {
    std::vector<uint8_t> data, bss, own, sound;
    uint8_t tools[slugnc::kKept];
    bool toolsToo = false;

    static void Copy(std::vector<uint8_t> &to, const char *from, const char *end) {
        to.resize(static_cast<size_t>(end - from));
        std::memcpy(to.data(), from, to.size());
    }

    void Keep() {
        Copy(data, lag_data_lo, lag_data_hi);
        Copy(bss, lag_bss_lo, lag_bss_hi);
        size_t n = 0;
        for (int i = 0; i < 5; i++) n += board.own_size[i];
        own.resize(n);
        uint8_t *to = own.data();
        for (int i = 0; i < 5; to += board.own_size[i++])
            if (board.own_size[i]) std::memcpy(to, board.own[i], board.own_size[i]);
        if (sound.empty()) sound.resize(static_cast<size_t>(slug_sound_state(nullptr, nullptr, 0)));
        slug_sound_state(sound.data(), nullptr, static_cast<unsigned>(sound.size()));
        toolsToo = slugnc::Active();
        if (toolsToo) slugnc::Keep(tools);
    }

    void Put() const {
        std::memcpy(lag_data_lo, data.data(), data.size());
        std::memcpy(lag_bss_lo, bss.data(), bss.size());
        const uint8_t *from = own.data();
        for (int i = 0; i < 5; from += board.own_size[i++])
            if (board.own_size[i]) std::memcpy(board.own[i], from, board.own_size[i]);
        slug_sound_state(nullptr, sound.data(), static_cast<unsigned>(sound.size()));
        if (toolsToo) slugnc::Put(tools);
    }
};

size_t Pixels() { return static_cast<size_t>(ng_screen_w) * 224; }

/* ---- what is on */
int OneLess() { return Value(SLUG_LAG_one_frame_less) != 0 && slug::guard.Less(); }

/* The hit boxes are the game's own of the frame on show, and are not kept: none is run ahead while they are */
bool Boxes() { return slug_train_option_get("hit_boxes") > 0; }

bool RapidFire() { return slug_rapid_on() != 0; } /* Its presses are counted by the frames run */

/* ---- the game's own lag, found in play: from one moment, frames are run with the stick as it is and pushed, by turns,
 * one for each frame shown, until their pictures differ (as port/main.cpp's look, its numbers) */
constexpr int kLagFrames = 10, kLagTries = 5;
constexpr long kLagEvery = 240, kLagSteadyEvery = 3600, kLagAway = 120;

struct Lag {
    int found[kLagTries] = {}, tries = 0, game = 0;
    long nextAt = 0, away = 0;
    int look = 0;
    uint64_t plain[kLagFrames] = {};
    ng_input_t held{};
    Moment way[2];
} lag;

long frames = 0; /* run since the start */
double portMs = 0;
int presses = 0;

bool Steady() {
    if (lag.tries < kLagTries) return false;
    for (int i = 1; i < kLagTries; i++)
        if (lag.found[i] != lag.found[0]) return false;
    return true;
}

void Found(int found) {
    lag.found[lag.tries++ % kLagTries] = found;
    int best = 0, bestCount = 0;
    const int n = std::min(lag.tries, kLagTries);
    for (int i = 0; i < n; i++) {
        int count = 0;
        for (int j = 0; j < n; j++) count += lag.found[j] == lag.found[i];
        if (count > bestCount || (count == bestCount && lag.found[i] < best)) best = lag.found[i], bestCount = count;
    }
    lag.game = best;
    if (getenv("SLUG_LAG_LOG"))
        fprintf(stderr, "input lag: frame %ld: the game shows a press %d frames on (try %d; most often %d)\n", frames,
            found, lag.tries, lag.game);
}

bool Playing() {
    static const slugqol::Facts &facts = []() -> const slugqol::Facts & {
        const std::string name = std::filesystem::path(ng_slot_file()).filename().string();
        return slugqol::FactsOf(name.rfind("mslugx", 0) == 0 ? 'X' : name.rfind("mslug2", 0) == 0 ? '2' : '1');
    }();
    return slugqol::Mission(facts, bus_wram()) != 0;
}

/* The frames the game takes, One frame less already taken off (as 3, 4 and 5 count it); and those run-ahead can take
 * off (-1: not known yet) */
int Game() { return lag.game ? std::max(1, lag.game - OneLess()) : 0; }

int Hideable() { return lag.game ? Game() - 1 : -1; }

/* ---- the frames ahead */
neogecomp::AutoAhead autoAhead(slug::kFrameMs);
bool autoWas = false;
Moment now, before; /* The game's own; before the last frame, for Early frame */
std::vector<uint32_t> own, shown;
bool ahead = false; /* `shown` is what to show */
slug::Held held;
bool holding = false; /* ... and it is an earlier frame's, until the game has caught up with it */
int level = 0;        /* The frames run ahead for it, One frame less not counted */
double boardMs = 0;
int boardFrames = 0;

void Timed(const ng_input_t *in, int short_) {
    const auto from = Clock::now();
    if (slugnc::Active()) slugnc::Before();
    const int sixty =
        board.sixty ? *board.sixty : 0; /* 60fps keeps nothing of a frame that is not the game's next one */
    if (sixty) *board.sixty = 0;
    board.run(in, short_);
    if (sixty) *board.sixty = sixty;
    if (!short_ && slugnc::Active()) slugnc::Ran();
    boardMs += Ms(from, Clock::now());
    boardFrames++;
}

int Level() {
    const int choice = Value(SLUG_LAG_run_ahead);
    if (choice != neogecomp::kRunAheadAuto)
        autoWas = false;
    else if (!autoWas)
        autoAhead.Reset(), autoWas = true;
    const int asked = choice ? neogecomp::AheadFrames(choice, autoAhead.Level(), Hideable()) : 0;
    return choice == neogecomp::kRunAheadAuto ? asked : slug::guard.Ahead(asked);
}

/* The last picture's time: whether what was chosen still fits */
void Watch(double host, double each) {
    const int choice = Value(SLUG_LAG_run_ahead);
    const bool own = choice == neogecomp::kRunAheadAuto;
    if (slug::guard.Frame(choice * 2 + (Value(SLUG_LAG_one_frame_less) != 0),
            own || !choice ? 0 : neogecomp::AheadFrames(choice, 0, Hideable()), Value(SLUG_LAG_one_frame_less) != 0,
            !own || !autoAhead.Level(), host, each) &&
        getenv("SLUG_LAG_LOG"))
        fprintf(stderr, "input lag: frame %ld: %d of what was chosen left out\n", frames, slug::guard.Taken());
}

bool may = false; /* Not while rewinding, stopped, on the way to a mission or going faster: the frame shown is then the
                     game's own */

void RunAhead(const ng_input_t *in) {
    ahead = false;
    level = may ? Level() : 0;
    const int count = may ? level + OneLess() : 0;
    holding = !shown.empty() && held.Frame(frames + count);
    if (holding && shown.size() == Pixels()) {
        ahead = true;
        return;
    }
    holding = false;
    if (!count) return;
    now.Keep();
    own.assign(board.picture, board.picture + Pixels());
    for (int i = 0; i < count; i++) Timed(in, i == count - 1);
    shown.assign(board.picture, board.picture + Pixels());
    std::memcpy(board.picture, own.data(), own.size() * 4);
    now.Put();
    ahead = true;
}

/* One frame of the look */
void Look() {
    const int step = lag.look - 1, way = step % 2, n = step / 2;
    ng_input_t in = lag.held;
    if (way)
        in.p1 =
            static_cast<uint8_t>(in.p1 & NG_LEFT ? in.p1 & ~NG_LEFT : in.p1 ^ NG_RIGHT); /* Never both ways at once */
    now.Keep();
    own.assign(board.picture, board.picture + Pixels());
    lag.way[way].Put();
    Timed(&in, 0);
    uint64_t h = 0xCBF29CE484222325ull;
    for (size_t i = 0; i < Pixels(); i++) h = (h ^ board.picture[i]) * 0x100000001B3ull;
    lag.way[way].Keep();
    std::memcpy(board.picture, own.data(), own.size() * 4);
    now.Put();
    lag.look++;
    if (!way)
        lag.plain[n] = h;
    else if (h != lag.plain[n])
        lag.look = 0, Found(n + 1);
    else if (n + 1 == kLagFrames)
        lag.look = 0;
}

void LookNow(const ng_input_t *in) {
    static bool was = false;
    const bool on = Value(SLUG_LAG_input_lag) || Value(SLUG_LAG_run_ahead);
    if (on != was) {
        lag.look = lag.tries = lag.game = 0;
        lag.nextAt = 0;
        presses = 0;
        was = on;
    }
    if (!on || !may) return;
    const bool in_play = Playing();
    if (in_play && lag.away >= kLagAway) lag.nextAt = std::min(lag.nextAt, frames);
    lag.away = in_play ? 0 : lag.away + 1;
    if (lag.look) {
        Look();
    } else if (frames >= lag.nextAt && in_play) {
        lag.nextAt = frames + (Steady() ? kLagSteadyEvery : kLagEvery);
        lag.held = {};
        lag.held.p1 = in->p1;
        lag.held.p2 = in->p2;
        lag.way[0].Keep();
        lag.way[1] = lag.way[0];
        lag.look = 1;
    }
}

/* ---- Early frame */
struct Early {
    bool pending = false;
    uint64_t before = 0, read = 0;
    ng_input_t in{};
} early;

uint64_t Packed(const ng_input_t &in) { return port::PackEarlyControls(in.p1, in.p2); }

/* ---- the readouts */
uint8_t late[60];
int lateAt = 0, lateCount = 0;
bool lateNow = false;
Clock::time_point awake, runFrom;
bool awakeKnown = false;

#ifdef SLUG_TEST
uint64_t Hash(const void *v, size_t n) {
    const uint8_t *x = static_cast<const uint8_t *>(v);
    uint64_t h = 0x845914529b9a31cdull ^ n, k;
    for (; n >= 8; n -= 8, x += 8) std::memcpy(&k, x, 8), h = (h ^ k) * 1099511628211ull;
    while (n--) h = (h ^ *x++) * 1099511628211ull;
    return h;
}

extern "C" uint16_t lspc_vram[];
extern "C" int64_t ng_cycles;

/* SLUG_LAG_STATE=file: the game as it is when a frame begins: frame, work RAM, video RAM, sound chip, clock; then what
 * the last frame showed: the frames ahead, the picture shown, the game's own, ms on the clock, ms of the frame's work
 * (slug::WorkMs), frames of the game run */
void Log(bool begins, double ms) {
    static FILE *f = getenv("SLUG_LAG_STATE") ? fopen(getenv("SLUG_LAG_STATE"), "w") : nullptr;
    if (!f) return;
    static double worked = 0, left = 0; /* The work of a frame, this log's not counted */
    const double in = slug::WorkMs();
    worked += in - left;
    if (begins) {
        static std::vector<uint8_t> chip(static_cast<size_t>(slug_sound_state(nullptr, nullptr, 0)));
        slug_sound_state(chip.data(), nullptr, static_cast<unsigned>(chip.size()));
        fprintf(f, "B,%ld,%016llx,%016llx,%016llx,%lld\n", frames, (unsigned long long)Hash(bus_wram(), 65536),
            (unsigned long long)Hash(lspc_vram, 0x8600 * 2), (unsigned long long)Hash(chip.data(), chip.size()),
            (long long)ng_cycles);
    } else {
        fprintf(f, "S,%ld,%d,%016llx,%016llx,%.3f,%.3f,%d,%d\n", frames, ahead ? level + OneLess() : 0,
            (unsigned long long)Hash(lag_shown(), Pixels() * 4), (unsigned long long)Hash(board.picture, Pixels() * 4),
            ms, worked, boardFrames, lateNow);
        worked = 0;
    }
    left = slug::WorkMs();
}

/* SLUG_LAG_GUARD=1: every variable of the program outside the block is looked at around the frames ahead; those that a
 * frame changes are listed */
extern "C" char __ImageBase;

struct Guard {
    struct Part {
        char *at;
        size_t size;
        std::vector<char> was;
    };

    std::vector<Part> parts;
    bool on = getenv("SLUG_LAG_GUARD") != nullptr;
    std::vector<bool> said;

    void Before() {
        if (!on) return;
        if (parts.empty()) {
            char *base = &__ImageBase, *pe = base + *reinterpret_cast<int *>(base + 0x3C);
            const int n = *reinterpret_cast<uint16_t *>(pe + 6);
            char *s = pe + 24 + *reinterpret_cast<uint16_t *>(pe + 20);
            for (int i = 0; i < n; i++, s += 40)
                if (*reinterpret_cast<uint32_t *>(s + 36) & 0x80000000u)
                    parts.push_back(
                        {base + *reinterpret_cast<uint32_t *>(s + 12), *reinterpret_cast<uint32_t *>(s + 8), {}});
            said.assign(1u << 24, false);
        }
        for (Part &part : parts) part.was.assign(part.at, part.at + part.size);
    }

    void After() {
        if (!on) return;
        for (const Part &part : parts)
            for (size_t i = 0; i < part.size; i += 8) {
                char *a = part.at + i;
                if (std::memcmp(a, part.was.data() + i, std::min<size_t>(8, part.size - i)) == 0) continue;
                const size_t rva = static_cast<size_t>(a - &__ImageBase);
                if ((rva >> 3) < said.size() && !said[rva >> 3]) {
                    said[rva >> 3] = true;
                    fprintf(stderr, "guard: frame %ld: %06zx changed\n", frames, rva);
                }
            }
    }
};

Guard guard;
#endif
} // namespace

extern "C" {
void lag_init(const slug_lag_board *b) { board = *b; }

int lag_on(void) { return Value(SLUG_LAG_run_ahead) || Value(SLUG_LAG_early_frame) || Value(SLUG_LAG_one_frame_less); }

/* turning one on turns the other off, slug_either.h; this only where both are on all the same: 60fps makes no picture
 * then */
void lag_options_off(void) {
    for (size_t i = 0; i < Mine().list.size(); i++)
        if (slug::IsLagOption(Mine().list[i].name) && Mine().values[i]) Mine().Set(i, 0);
}

void lag_sixty(void) {
    static bool paused;
    if (!slug_fps60) return;
    if (lag_on())
        slug_fps60(0), paused = true;
    else if (paused && !holding)
        slug_fps60(qol_fps60()), paused = false;
}

int lag_watch(void) { return Value(SLUG_LAG_early_frame) || Value(SLUG_LAG_input_lag); }

static slug::Times times;
static Clock::time_point begun;

void lag_before(const ng_input_t *in) {
#ifdef SLUG_TEST
    Log(true, 0);
    /* SLUG_LAG_SWITCH=FRAME,...: the rows Run-ahead (2 frames) and One frame less on or off in play; SLUG_60_SWITCH:
     * 60fps's */
    const auto listed = [](const char *at) {
        for (; at; at = std::strchr(at, ','), at = at ? at + 1 : at)
            if (std::atol(at) == frames) return true;
        return false;
    };
    const bool lagRow = listed(getenv("SLUG_LAG_SWITCH")), sixtyRow = listed(getenv("SLUG_60_SWITCH"));
    if (lagRow) {
        const bool on = !lag_on();
        Mine().Set(SLUG_LAG_run_ahead, on ? 3 : 0);
        Mine().Set(SLUG_LAG_one_frame_less, on);
    }
    if (sixtyRow) qol_fps60_set(!qol_fps60());
    if (lagRow || sixtyRow || (!frames && getenv("SLUG_60_SWITCH")))
        fprintf(stderr, "rows %ld: 60fps %d, run-ahead %d, one frame less %d\n", frames, qol_fps60(),
            Value(SLUG_LAG_run_ahead), Value(SLUG_LAG_one_frame_less));
#endif
    if (!awakeKnown) awake = Clock::now(); /* No window: checks */
    begun = Clock::now();
    boardMs = 0;
    boardFrames = 0;
    early.pending = Value(SLUG_LAG_early_frame) && frames >= slug::From() && !RapidFire() && !slug_train_fast() &&
        !slug_train_stopped();
    if (early.pending) {
        before.Keep();
        early.before = early.read;
    }
    early.in = *in;
    early.read = Packed(*in);
    static const bool checked = getenv("SLUG_LAG_STATE") != nullptr; // A check without a window counts too
    if (checked) lag_speed_wanted = 1;
    if (!lag_speed_wanted) lateNow = false;
    runFrom = Clock::now();
}

void lag_after(const ng_input_t *in, int quiet) {
    boardMs += Ms(runFrom, Clock::now());
    boardFrames++;
    frames++;
    lateCount -= late[lateAt];
    late[lateAt] = lateNow;
    lateCount += late[lateAt];
    lateAt = (lateAt + 1) % 60;
    may = !quiet && frames >= slug::From() && !slug_train_stopped() && !Boxes() && !cap12_plays();
#ifdef SLUG_TEST
    /* SLUG_LAG_AGAIN=1: every fifth frame is run again as if it had been started with other controls (Early frame) */
    static const bool again = getenv("SLUG_LAG_AGAIN") != nullptr;
    if (again && early.pending && may && frames % 5 == 0) {
        ng_input_t wrong = *in;
        wrong.p1 ^= 0x10;
        before.Put();
        Timed(&wrong, 0);
        early.before = early.read = Packed(wrong);
        lag_again(in);
    }
    guard.Before();
#endif
    LookNow(in);
    RunAhead(in);
#ifdef SLUG_TEST
    if (double host, each; slug::Pretend(frames, ahead ? level + OneLess() : 0, host, each) && may) Watch(host, each);
#endif
    times.Add(Ms(begun, Clock::now()));
#ifdef SLUG_TEST
    guard.After();
    Log(false, Ms(awake, Clock::now()));
#endif
}

void lag_idle(void) {
    ahead = holding = early.pending = may = false;
    held.Reset();
    lag.look = 0;
}

void lag_lost(void) { lag_idle(); }

const uint32_t *lag_shown(void) { return ahead ? shown.data() : board.picture; }

const uint32_t *lag_out(const uint32_t *picture) {
#ifdef SLUG_TEST /* SLUG_LAG_OUT=file: every picture handed to the window, 60fps's too */
    static FILE *f = getenv("SLUG_LAG_OUT") ? fopen(getenv("SLUG_LAG_OUT"), "w") : nullptr;
    if (f) fprintf(f, "%ld,%016llx\n", frames, (unsigned long long)Hash(picture, Pixels() * 4));
#endif
    return picture;
}

int lag_look(const ng_input_t *held, int due) {
    if (!Value(SLUG_LAG_early_frame)) return LAG_WAIT;
    switch (port::EarlyLook(early.before, early.read, Packed(*held), early.pending, due != 0, may && !RapidFire())) {
    case port::EarlyStep::Again:
        return LAG_AGAIN;
    case port::EarlyStep::Start:
        return LAG_START;
    default:
        return LAG_WAIT;
    }
}

const uint32_t *lag_again(const ng_input_t *held) {
    const uint64_t amended = port::EarlyAmendedAll(early.before, early.read, Packed(*held));
    early.read = amended;
    early.in.p1 = static_cast<uint8_t>(amended);
    early.in.p2 = static_cast<uint8_t>(amended >> 16);
    before.Put();
    Timed(&early.in, 0);
    slug_train_amend(&early.in);
    cap12_amend(&early.in);
    qol_amend();
    RunAhead(&early.in);
    return lag_shown();
}

void lag_settle(void) { early.pending = false; }

void lag_awake(void) {
    awake = Clock::now();
    awakeKnown = true;
}

void lag_presented(void) {
    if (!awakeKnown) return;
    const double host = Ms(awake, Clock::now());
    if (may && boardFrames) Watch(host, boardMs / boardFrames);
    if (Value(SLUG_LAG_run_ahead) == neogecomp::kRunAheadAuto && may && boardFrames) {
        autoAhead.Cap(neogecomp::AutoCap(Hideable()));
        if (autoAhead.Frame(host, std::max(0.0, host - boardMs), boardMs / boardFrames) && getenv("SLUG_LAG_LOG"))
            fprintf(stderr, "run-ahead auto: frame %ld: %s\n", frames, autoAhead.Why());
    }
}

void lag_press(double ms) {
    if (ms < 0 || ms >= 250) return;
    portMs = presses ? portMs * 0.9 + ms * 0.1 : ms;
    presses++;
}

/* As machine/neogeo.cpp: at the end of the picture a game that is done waits for the vertical blank: it is stopped, or
 * goes round in a small loop */
void lag_line(int last) {
    static ng_cpu_t was;
    if (!last) {
        was = ng_cpu;
        return;
    }
    const int64_t pc = static_cast<int64_t>(ng_cpu.pc) - static_cast<int64_t>(was.pc);
    int d = 0;
    for (int i = 0; i < 8; i++) d += ng_cpu.d[i] != was.d[i];
    lateNow = !ng_cpu.stopped && !(pc >= -32 && pc <= 32 && !std::memcmp(ng_cpu.a, was.a, sizeof was.a) && d <= 1);
}

int lag_late(void) { return lateCount; }

const char *lag_note(void) {
    static const char *words = nullptr;
    static Clock::time_point since;
    if (const char *now = slug::guard.Say()) words = now, since = Clock::now();
    if (words && Ms(since, Clock::now()) > 4000) words = nullptr;
    return words;
}

const char *lag_words(void) {
    static std::string words;
    if (!Value(SLUG_LAG_input_lag)) return nullptr;
    const int game = Game(), later = game && slug_fps60 && qol_fps60() && !lag_on(); /* 60fps's own frame */
    words = slug::LagWords(game + later, ahead ? level : 0, presses ? portMs : -1);
    return words.c_str();
}
}

namespace slug {
void AddLagRows(recomp::MenuConfig &mc) {
    const size_t first = mc.features.size(), count = Mine().list.size();
    for (const recomp::FeatureInfo &feature : Mine().list)
        mc.features.push_back({feature.category, feature.title,
            slug::IsLagOption(feature.name) && slug_fps60 ? feature.description + SLUG_EITHER_LAG_WORDS
                                                          : feature.description,
            feature.choices});
    const auto mine = [first, count](size_t i) { return i >= first && i < first + count; };
    mc.value = [=, value = std::move(mc.value)](size_t i) {
        return mine(i) ? Mine().values[i - first] : value ? value(i) : 0;
    };
    mc.setValue = [=, setValue = std::move(mc.setValue)](size_t i, int v) {
        if (mine(i))
            Mine().Set(i - first, v);
        else if (setValue)
            setValue(i, v);
    };
    mc.defaultValue = [=, defaultValue = std::move(mc.defaultValue)](
                          size_t i) { return mine(i) || !defaultValue ? 0 : defaultValue(i); };
}

void ResetLag() {
    for (size_t i = 0; i < Mine().list.size(); i++)
        if (Mine().values[i]) Mine().Set(i, 0);
}
} // namespace slug
