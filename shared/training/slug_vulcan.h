#pragma once

namespace neogecomp {
struct Board;
}

namespace slugvulcan {
void AddHooks();                  /* Once the board is there */
bool Hooks();                     /* This game's needs them */
void Before(neogecomp::Board &b); /* Before each frame */
} // namespace slugvulcan

bool slug_vulcan_on(); /* chosen, and a game is under way (slug_nc.cpp) */
