// SPDX-License-Identifier: GPL-3.0-only
// The scene hooks of the game this program is built for (margin/scenes.h). A game without any uses margin::NoScenes.
#pragma once
#include "select.h"
#if MARGIN_GAME == 4
#include "../ms4/scenes/scenes.h"

namespace margin {
using Scene = ms4::Scenes;
}
#elif MARGIN_GAME == 5
#include "../ms5/scenes/scenes.h"

namespace margin {
using Scene = ms5::Scenes;
}
#endif
