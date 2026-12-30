// Score attack in all six games: the run, its table of best scores and the box at its end. The rules are neogecomp's
// (runtime/runngun.cpp, OnBeforeFrame and OnAfterFrame: one player, one credit, the first mission, no cheats); the place
// in the game's own words where a run is over, the table and the box are here. Used by 1, 2 and X (slug_training.cpp,
// slug_nc.cpp) and by 3, 4 and 5 (main345.cpp).
#pragma once
#ifdef __cplusplus
#include "slug_timer.h"
#include <cstdint>
#include <string>
#define SLUG_RUN_TITLE "Speedrun"
#define SLUG_RUN_WORDS                                                                                                 \
    "Play the whole game against the clock. For one player, from Mission 1. The time starts when you land and stops "  \
    "with the last hit on the last boss. No saves, rewind, fast forward, cheats or training. This leaves the game "    \
    "you're in."
namespace port { class Hud; }
namespace slugattack {

// ---- the kit's (runngun.cpp) ----
void Begin(const std::string &folder, bool timed = false); // the board is made anew for a run (`folder`: the table's, without the launcher). timed: a Speedrun
// A frame of it was played. player1: the system's word (1 playing, 2 at the CONTINUE count, 3 out: also all through the
// ending of 2 and X); mode: the system's (2 a game, 1 the title and the demos); fast: the 200% processor
bool Step(int player1, int mode, bool game, uint32_t score, bool fast);
void Leave();                                   // the player went away (Reset, quitting, a new game): the score so far counts
void Time(uint64_t frame, const slugtimer::Look &look, double rate); // a frame of a Speedrun was played (nothing in a Score attack)
void Rules(const std::string &level, const std::string &lives); // of a Speedrun, for its box
void Soldier(const char *name);                  // the one the select is on
void Say(const std::string &words);
std::string Readout();
// ---- the players' ----
// The table is one for the game, slug_attack_table.h; the go-between says where (SLUG_ATTACK_TABLE) and what the game is played as
// (SLUG_ATTACK_KIND: "area=full shape=16:9 machine=arcade version=turbo")
void Used(bool rapidFire, bool vulcanFix);      // on now: every frame, or whenever
bool Asked();                                   // the launcher's --start attack (SLUG_START), and no save to be loaded
bool Timed();                                   // on, and a Speedrun
std::string Clock();                            // its time, always on the screen
uint32_t ClockColor();                          // white while it runs, amber once it stands
bool On();                                      // from the start to the answer at the end: no tools, cheats or autosave
bool Playing();                                 // on, and not yet over
bool Over();                                    // the box is open
void Drop();                                    // a save was loaded: this attempt is gone and counts for nothing
std::string Said();                             // words for the player, once
struct Hold { bool others, start, all; };
Hold Held();                                    // what the game may not have now: player 2 and the coins; Start; anything
enum { kUp = 1, kDown = 2, kLeft = 4, kRight = 8, kYes = 16 };
enum Answer { kNothing, kAgain, kTitle };
Answer Buttons(uint32_t held);                  // while Over(): what is held now, every frame
void Draw(port::Hud &hud);
// The difficulty, lives and time of a run are the arcade's (4, 3, 60). The board reads them as it starts, so a game that
// was started with others is started again by the launcher's go-between: with these for a run (78), with the player's own
// afterwards, from the title (79). 0: this board will do
int RestartToBegin();
int RestartToTitle();
}
extern "C" {
#endif
int slug_attack_on(void);
void slug_attack_rapid(void); /* (Rapid fire is on) */
#ifdef __cplusplus
}
#endif
