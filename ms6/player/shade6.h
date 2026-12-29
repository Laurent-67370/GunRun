// Shader, Shader list and Border of the other games (shading.cpp, slug_shader_list.h, slug_border.h, unchanged) for 6's window
#pragma once
#include <SDL3/SDL.h>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
namespace recomp { class Menu; struct MenuConfig; }
// after the window is there; opens what is wanted. remake: another window in its place, plain: one nothing has drawn to (HDR)
void shade6read(const std::string &settings, SDL_Window *window, bool vsync, std::function<SDL_Window *(bool plain)> remake);
void shade6vsync(bool on);	// each picture waits for the screen
bool shade6on();	// it draws the window, not the player
// the game's picture, first row at the top, red in the low byte, at x y w h of the window (from the top); layer: window's size or null, laid over it
void shade6show(const uint32_t *pixels, int width, int height, const SDL_FRect &where, bool shaded, const std::vector<uint32_t> *layer, int windowW, int windowH);
const std::vector<uint32_t> *shade6border(const SDL_FRect &where, int windowW, int windowH, bool &changed);	// null: none
void shade6behind(const uint32_t *under, int width, int height, const uint32_t *game, int gameW, int gameH, const SDL_FRect &where);	// HDR: what the menu is drawn over
void shade6keep(bool on);
bool shade6last(std::vector<uint32_t> &out, int &w, int &h);
bool shade6under(const uint32_t *pixels, int width, int height, int outW, int outH, std::vector<uint32_t> &out);
std::string shade6problem();	// once, to be said
// the menu's (menu6.cpp)
void shade6pages(recomp::MenuConfig &mc);
void shade6rows(recomp::MenuConfig &mc, recomp::Menu &menu, size_t row);
bool shade6stale();
void shade6refresh(recomp::MenuConfig &mc, bool opening);
bool shade6command(int id);
void shade6reset();
void shade6draw(const recomp::Menu &menu, uint32_t *pixels, int width, int height);
std::vector<std::string> shade6names();
std::string shade6words();
