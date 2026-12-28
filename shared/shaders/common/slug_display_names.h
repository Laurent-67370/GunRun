// SPDX-License-Identifier: GPL-3.0-only
// The Display page's Scaling and FPS counter as 3, 4 and 5 have them (runtime/features.cpp, with final/words.inc's
// words), for 1, 2 and X's menu: the same names in settings.ini, the same values in the same order.
#pragma once
#include "settings.h"
#include "../../slug_lag.h"

namespace neogecomp {
inline std::vector<recomp::FeatureInfo> SlugDisplayFeatures(const char *category) {
    return {
        {"integer_scale", category, SLUG_SIZE_WHOLE, SLUG_SIZE_WORDS, 0, {}},
        {"fps_counter", category, "FPS counter", SLUG_FPS_WORDS, 0, {SLUG_FPS_CHOICES}},
    };
}
} // namespace neogecomp
