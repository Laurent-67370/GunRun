// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>

namespace neogecomp::romset {
// Another folder for the sets a set needs (neogeo.zip), looked in after the set's own: the launcher's roms folder.
// Empty: none. Set once at the start.
inline std::string more_parents;
} // namespace neogecomp::romset
