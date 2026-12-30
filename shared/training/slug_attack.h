// Score attack in all six games: the run, its table of best scores and the box at its end. The rules are neogecomp's
// (runtime/runngun.cpp, OnBeforeFrame and OnAfterFrame: one player, one credit, the first mission, no cheats); the
// place in the game's own words where a run is over, the table and the box are here. Used by 1, 2 and X
// (slug_training.cpp, slug_nc.cpp) and by 3, 4 and 5 (games345/main.cpp).
//
// Speedrun is the same run against the clock (slug_timer.h) instead of for the score: with the player's own difficulty,
// lives and speed, and continues are allowed and counted.
#pragma once
#ifdef __cplusplus
#include "../slug_timer.h"
#include <cstdint>
#include <string>
#define SLUG_RUN_TITLE "Speedrun"
#define SLUG_RUN_WORDS                                                                                                 \
    "Play the whole game against the clock. For one player, from Mission 1. The time starts when you land and stops "  \
    "with the last hit on the last boss. No saves, rewind, fast forward, cheats or training. This leaves the game "    \
    "you're in."

namespace port {
class Hud;
}

namespace slugattack {

// ---- the kit's (runngun.cpp) ----
// The board is made anew for a run (`folder`: the table's, without the launcher). timed: a Speedrun
void Begin(const std::string &folder, bool timed = false);
// A frame of it was played. player1: the system's word (1 playing, 2 at the CONTINUE count, 3 out: also all through the
// ending of 2 and X); mode: the system's (2 a game, 1 the title and the demos); fast: the 200% processor
bool Step(int player1, int mode, bool game, uint32_t score, bool fast);
// The player went away (Reset, quitting, a new game): the score so far counts
void Leave();
// A frame of a Speedrun was played. Does nothing in a Score attack
void Time(uint64_t frame, const slugtimer::Look &look, double rate);
// The difficulty and lives of a Speedrun, for its box. (1 to 5: from the go-between, SLUG_RUN_LEVEL and SLUG_RUN_LIVES)
void Rules(const std::string &level, const std::string &lives);
void Soldier(const char *name); // The one the select is on
void Say(const std::string &words);
std::string Readout();
// ---- the players' ----
// The table is one for the game, slug_attack_table.h; the go-between says where (SLUG_ATTACK_TABLE) and what the game
// is played as (SLUG_ATTACK_KIND: "area=full shape=16:9 machine=arcade version=turbo")
void Used(bool rapidFire, bool vulcanFix); // On now: every frame, or whenever
bool Asked();                              // The launcher's --start attack or speedrun (SLUG_START), and no save
bool AskedTimed();                         // ... speedrun
bool On();                                 // From the start to the answer at the end: no tools, cheats or autosave
bool Playing();                            // On, and not yet over
bool Over();                               // The box is open
void Drop();                               // A save was loaded: this attempt is gone and counts for nothing
std::string Said();                        // words for the player, once
bool Timed();                              // On, and a Speedrun
std::string Clock();                       // A Speedrun's time: always on the screen while it is On
uint32_t ClockColor();                     // White while it runs, amber once it stands
const char *NotHere();                     // "NOT IN SCORE ATTACK", or in a Speedrun

struct Hold {
    bool others, coins, start, all;
};

// Player 2's Start is held or not, before it is taken away: a Speedrun says why nothing comes of it
void Second(bool start);

// What the game may not have now: player 2; the coins; Start; anything
Hold Held();

enum { kUp = 1, kDown = 2, kLeft = 4, kRight = 8, kYes = 16 };

enum Answer { kNothing, kAgain, kTitle };

Answer Buttons(uint32_t held); // While Over(): what is held now, every frame
void Draw(port::Hud &hud);
// The difficulty, lives and time of a run are the arcade's (4, 3, 60). The board reads them as it starts, so a game
// that was started with others is started again by the launcher's go-between: with these for a run (78), with the
// player's own afterwards, from the title (79) or for a Speedrun (80). 0: this board will do
int RestartToBegin(bool timed = false);
int RestartToTitle();
} // namespace slugattack

extern "C" {
#endif
int slug_attack_on(void);
const char *slug_attack_not_here(void);
void slug_attack_rapid(void); /* Rapid fire is on */
#ifdef __cplusplus
}
#endif
