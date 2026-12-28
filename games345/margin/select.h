// SPDX-License-Identifier: GPL-3.0-only
// Which game this program is built for: its table. (Its scene hooks: select_scenes.h, for the video only.)
// A player is one game's translated code, so this is settled when it is compiled: MARGIN_GAME is 4 or 5 (build.py).
#pragma once
#if MARGIN_GAME == 4
#include "../ms4/scenes/table.h"

namespace margin {
inline constexpr const Game &game = ms4::table;
}
#elif MARGIN_GAME == 5
#include "../ms5/scenes/table.h"

namespace margin {
inline constexpr const Game &game = ms5::table;
}
#endif
