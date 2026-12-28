// Shader, Shader list and Border, as in the other games (../shade: their own code), over the runtime's presenter (rex/ui/shades.h).
// Kept in settings.ini as there: the launcher's (MSXX_SETTINGS), or beside options.txt.
#pragma once
#include <cstddef>
#include <string>
namespace recomp { class Menu; struct MenuConfig; }
namespace metalslugxx {
void ReadShades();              // before the first picture
void ShadeStep();               // at every picture
void ShadeOnly(const std::string& file);  // tests: this preset; "" = none
bool BorderOff();               // no border now, only black
bool ShadeShown();              // a shader or a border is drawn
// the menu's
void ShadePages(recomp::MenuConfig& c);
void ShadeRows(recomp::MenuConfig& c, recomp::Menu& menu, size_t shader_row);
void ShadeRefresh(recomp::MenuConfig& c, bool opening);
bool ShadeStale();
bool ShadeCommand(int id);
void ShadeReset();
std::string ShadeTrouble();     // once, to be said to the player
}  // namespace metalslugxx
