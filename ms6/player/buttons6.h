// Keys and gamepad buttons of 6: the launcher's Controllers page and "Set up buttons" of the other games (button_panel.h), with one button more.
// Kept in settings.ini as there: [keyboard1], [gamepad1] ... b1 to b4 mean the same in all games (shot, jump, bomb, weapon); b5: Slug attack.
#pragma once
#include <SDL3/SDL.h>
#include <cstdint>
#include <string>
#include <vector>
void buttons6read(const std::string &settings);	// nothing said there: the usual ones
void buttons6now(const std::vector<SDL_Gamepad *> &pads, const bool *keys, unsigned out[2]);	// up 1, down 2, left 4, right 8, b1..b5 16.., start 512, coin 1024
unsigned buttons6tools(const std::vector<SDL_Gamepad *> &pads, const bool *keys);	// back to the point 1, set it 2, replay 4, fast forward 8 (after buttons6now)
bool buttons6fast(const std::vector<SDL_Gamepad *> &pads, const bool *keys);	// Fast forward's key, or the gamepad button the player chose for it (not the usual one)
unsigned buttons6states(const std::vector<SDL_Gamepad *> &pads, const bool *keys);	// Save state 1, Load state 2, the slot before 4, after 8, Quit to launcher 16 (after buttons6now)
bool buttons6bound(SDL_Scancode key);	// one of the player's for anything at all: then it is no fixed one
bool buttons6uses(SDL_Scancode key);	// one of the player's: then it is no shortcut
void buttons6setup();	// the panel
bool buttons6open();
const char *buttons6event(const SDL_Event &e, int width, int height, float scale);	// a word for the menu when it closes, else null
void buttons6draw(uint32_t *pixels, int width, int height);
const char *buttons6reset();	// first press asks, second does it
void buttons6rumble(int player, int strength);	// both motors, 0 to 65535
