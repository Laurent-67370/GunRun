// The RetroArch shaders drawn over the game's picture, one after another, and the picture round it. Asked for from any thread;
// made and drawn by the presenter (d3d12_shade.cpp), which then says what became of each.
#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace rex::ui {
struct ShadeParameter {
  std::string name, description;
  float initial = 0, minimum = 0, maximum = 1, step = 0.1f;  // initial: as the preset has it
};
struct Shade {
  std::string key, file;  // file: the .slangp, UTF-8
  int size = 0;           // what the next one gets: n times what this one got, 0 as it seems right, -1 the window's size
  int natural = 2;        // (for 0)
};
struct ShadeState {
  std::string key, file, problem;  // problem "": it draws
  std::vector<ShadeParameter> parameters;
};
bool ShadesAvailable(std::string& why);
uint32_t SetShades(std::vector<Shade> shades, bool again);  // the number of this list
bool ShadesDone(uint32_t number, std::vector<ShadeState>& states);  // false: not made yet
void SetShadeValue(const std::string& key, const std::string& name, float value);

// Where the game's picture is in the window, and the window's size, as last drawn; false: not yet
struct PicturePlace { int x = 0, y = 0, width = 0, height = 0, window_width = 0, window_height = 0; bool operator==(const PicturePlace&) const = default; };
bool ShownPlace(PicturePlace& place);
// Laid over the window under the menus, while the game's scene is shown and while it isn't: as large as the window (another
// size is not drawn), red in the low byte, alpha in the high. Empty: none.
void SetWindowLayers(std::vector<uint32_t> scene, std::vector<uint32_t> other, int width, int height);
}  // namespace rex::ui
