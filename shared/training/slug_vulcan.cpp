/* Vulcan Fix for 1, 2, Turbo and X.
 * X has its own (as 3, 4 and 5 have): a switch for each player, which only the home console's button page turns, and
 * which its guns read. Here it is turned on while a game is played, and nothing else is done. 1, 2 and Turbo have none:
 * here it is by the rules of 1's Neo Geo CD version (../cdref/VULCAN.md). Fire held on, the gun starts a new burst as
 * soon as the last is over; for its first three ticks the stick still turns it, then its angle stays until fire is let
 * go. The hooks sit where the game's own gun has just read its driver's controls, once a tick for each gun, whoever
 * drives. What the game has no place for, each gun's ticks left, is in the tools' own words (kept by rewind and saves).
 */
#include "slug_vulcan.h"
#include "runtime/native68k.h"
#include <cstdlib>
#include <cstdio>
extern "C" uint16_t bus_peek16(uint32_t);
using neogecomp::Board;
using neogecomp::M68K;

namespace slugvulcan {
namespace {
constexpr int kFirst = 48, kGuns = 12, kTicks = 3; /* Board::featureWords from 48: a gun's address << 4, its ticks */
constexpr uint32_t kFire = 0x10;

uint32_t &Gun(Board &board, uint32_t gun) {
    uint32_t *free = nullptr;
    for (int i = 0; i < kGuns; i++) {
        uint32_t &w = board.featureWords[kFirst + i];
        if (w >> 4 == (gun & 0xFFFFFF)) return w;
        if (!w && !free) free = &w;
    }
    if (!free) free = &board.featureWords[kFirst + (gun >> 4) % kGuns];
    *free = (gun & 0xFFFFFF) << 4;
    return *free;
}

void Forget(Board &board, uint32_t gun) {
    for (int i = 0; i < kGuns; i++)
        if (board.featureWords[kFirst + i] >> 4 == (gun & 0xFFFFFF)) board.featureWords[kFirst + i] = 0;
}

/* A tick with fire not pressed just now: 0 fire is up, 1 held and the stick still turns the gun, 2 held and locked */
int Tick(Board &board, uint32_t gun, bool held) {
    uint32_t &w = Gun(board, gun);
    if (!held) {
        w = (w & ~15u) | kTicks;
        return 0;
    }
    if (!(w & 15)) return 2;
    w--;
    return 1;
}

bool On() { return slug_vulcan_on(); }

/* ---- 1 ---- A2: the driver's controls, +2 held and +3 newly pressed; D0 has the latter. The gun (A6): +71 the stick's
 * direction, +7C shots left */
bool Fire1(M68K &c) {
    if (!On() || (c.d[0] & kFire)) return false;
    Board &board = static_cast<Board &>(c.bus);
    const uint32_t gun = c.a[6] & 0xFFFF;
    const int is = Tick(board, c.a[6], board.ram[(c.a[2] + 2) & 0xFFFF] & kFire);
    if (is == 2) board.ram[gun + 0x71] = 0;
    if (!is || board.ram[gun + 0x7C]) return false;
    board.ram[gun + 0x7D] = 0;
    c.pc = 0x04598C; /* Its own start of a burst, with its sound */
    return true;
}

bool Empty(M68K &c) {
    Forget(static_cast<Board &>(c.bus), c.a[6]);
    return false;
}

/* ---- 2 and Turbo ---- A0: the driver's controls, a word of the directions and what is newly pressed (in D0 too), and
 * a word of what is held. The gun (A6): +75 shots left, +73 how many a burst has. The shots of the new burst come at
 * the old one's pace: the ticks to the next one are left as they are (as X's own has it) */
bool Fire2(M68K &c) {
    if (!On() || (c.d[0] & kFire)) return false;
    Board &board = static_cast<Board &>(c.bus);
    const uint32_t gun = c.a[6] & 0xFFFF;
    const int is = Tick(board, c.a[6], board.ram[(c.a[0] + 3) & 0xFFFF] & kFire);
    if (is && !board.ram[gun + 0x75]) board.ram[gun + 0x75] = board.ram[gun + 0x73];
    if (is == 2) c.d[0] &= ~15u; /* No direction: the gun's own way of staying where it is */
    return false;
}

constexpr int kSwitched =
    47; /* Board::featureWords: 1 when the game's own switch was turned on here, + 2 and 4: the player's own two */
uint32_t ownSwitch; /* Where X keeps it: a byte for each player */

bool Is(uint32_t at, uint16_t one, uint16_t two) { return bus_peek16(at) == one && bus_peek16(at + 2) == two; }
} // namespace

void AddHooks() {
    static bool done;
    if (done) return;
    done = true;
    if (Is(0x045984, 0x0200, 0x0010) && Is(0x04598C, 0x303C, 0x108C) && Is(0x045942, 0x422E, 0x0071)) {
        AddHook(0x045984, "gun reads fire", Fire1);
        AddHook(0x045942, "gun without a driver", Empty);
    } else if (Is(0x0739E0, 0x0800, 0x0004) && Is(0x0739F6, 0x1D6E, 0x0073) && Is(0x0739AE, 0x1D7C, 0x0000) &&
        Is(0x0738F8, 0x206E, 0x000C)) {
        AddHook(0x0739E0, "gun reads fire", Fire2);
        AddHook(0x0739AE, "gun without a driver", Empty);
        AddHook(0x0738F8, "gun made", Empty);
    } else if (Is(0x0CA614, 0x41F9, 0x0010) && bus_peek16(0x0CA618) == 0xF084 && Is(0x03B636, 0x4EB9, 0x000C) &&
        bus_peek16(0x03B63A) == 0xA614) {
        ownSwitch = 0x10F084; /* 0CA614 reads it, for the gun at 03B636 */
    } else {
        fprintf(stderr, "[vulcan] the gun's code is not in this program: no Vulcan Fix\n");
    }
}

bool Hooks() { return !ownSwitch; }

void Before(Board &board) {
    if (!ownSwitch) return;
    uint8_t *own = board.ram + (ownSwitch & 0xFFFF);
    uint32_t &was = board.featureWords[kSwitched];
    if (On()) {
        if (!was) was = 1u | (own[0] ? 2u : 0u) | (own[1] ? 4u : 0u);
        own[0] = own[1] = 0xFF;
    } else if (was) { /* turned off since, or the game is over: as the player had it */
        own[0] = was & 2 ? 0xFF : 0;
        own[1] = was & 4 ? 0xFF : 0;
        was = 0;
    }
}
} // namespace slugvulcan
