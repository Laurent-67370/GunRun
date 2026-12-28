/* From neogecomp by Tommy McLeroy (GPL-3.0). Modified by deaconblue5 for GunRun, December 2026. */
// The part of neogecomp's runtime/game.h that its run-and-gun toolkit and Metal Slug facts use, for the players of
// 1, 2 and X: the same names, so that runngun.cpp and games/mslug*/src/game.cpp compile here as they are.
#pragma once
#include <menu.h>
#include <settings.h>
#include <inputs.h>
#include <soundtrack.h>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace neogecomp {

// The board as the facts see it (slug_nc.cpp keeps one): work RAM as the 68000 has it, the program, the frame since
// power-on, and the words the tools keep (saved with rewind's states).
struct Bus {};

struct Program {
    size_t size() const { return 0x900000; }

    uint8_t operator[](size_t at) const; // From 0x100000: the bank now mapped at 0x200000
};

struct Backup {
    uint8_t *data = nullptr;
    size_t length = 0;

    size_t size() const { return length; }

    uint8_t &operator[](size_t at) { return data[at]; }
};

struct Board : Bus {
    uint8_t *ram = nullptr;
    uint32_t featureWords[64] = {};
    Program program;

    struct {
        uint32_t bankBase = 0x100000;
        bool cartVectors = false;
    } l;

    uint64_t frame = 0;
    uint32_t dips = 0, system = 0;
    int cpuSpeed = 1;
    Backup backup;
};

struct HitBox {
    enum Kind : uint8_t {
        Hurt,
        Attack,
        Guard,
        Push,
        Throw,
        Throwable,
        ShotHurt,
        ShotAttack,
        Ship,
        Bullet,
        Body,
        Shot,
        Ground,
        Touch,
        Pickup,
        Zone,
        kKinds
    };

    float x0, y0, x1, y1;
    Kind kind;
    uint8_t owner = 2;
};

extern int boxSide;      // The wide picture's columns on each side of the board's own 320: a hit box there is given too
extern uint64_t boxStep; // The game's steps, counted: what each tested is kept by them
void NextBoxes(const Board &b); // A step begins: nothing tested in it yet
constexpr const char *kModesPage = "Alternative modes", *kTrainingPage = "Training mode";
constexpr int kUnseenStart = 1 << 16, kUnseenCoin = 1 << 17, kUnseenStart2 = 1 << 18;

struct Song {
    uint16_t number;
    const char *name;
    const char *title;
    bool once = false;
};

struct Game {
    std::vector<recomp::FeatureInfo> features;
    void (*beforeFrame)(Board &board, const std::vector<int> &values) = nullptr;
    void (*start)(Board &board) = nullptr;
    int (*unseen)(Board &board, const std::vector<int> &values) = nullptr;
    void (*beginNow)() = nullptr;
    void (*afterFrame)(Board &board, const std::vector<int> &values) = nullptr;
    void (*hitBoxes)(const Board &board, std::vector<HitBox> &out) = nullptr;
    std::vector<recomp::MenuCommand> commands;
    void (*command)(int which) = nullptr;
    std::string (*readout)(const Board &board) = nullptr;
    bool (*noCheats)(const Board &board) = nullptr;
    int (*stage)(const Board &board) = nullptr;
    Soundtrack::Config soundtrack;
    std::vector<Song> songs;
};
const Game &ThisGame();
const std::string &SavesDir();

} // namespace neogecomp
