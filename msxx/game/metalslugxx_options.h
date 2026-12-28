// The rows of the shared menu that this game did not have (volume and integer scale are in the runtime).
// Every one is a setting the launcher can pass as --name=value; the defaults leave the game as it was.
#pragma once
#include <memory>

#include <rex/ui/imgui_dialog.h>
#include <rex/ui/imgui_drawer.h>

namespace metalslugxx {
void StartOptions();                                                      // once the game's memory exists
}  // namespace metalslugxx
