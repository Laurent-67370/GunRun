// The in-game menu's tabs in all six games, by the usual names: Game, Display, Audio, Controls, System, Training,
// Cheats. After recomp::layout::Tabbed (and what the host takes out of its tabs). The features' categories say which
// tab they are on.
#pragma once
#include "menu.h"
#include "menu_layout.h"
#include "slug_names.h"
#include <algorithm>
#include <string>
#include <vector>

namespace slug {
// Absent: not in this game; Picture: Display's first rows, in 1, 2 and X
constexpr const char *kAudio = "Audio", *kControls = "Controls", *kSystem = "System", *kAbsent = "Absent",
                     *kPicture = "Picture";

// keys: the ids of the actions that belong on Controls; the other actions (a coin, the test menu) go to System
inline void Tabs(recomp::MenuConfig &mc, const std::vector<int> &keys = {}) {
    using recomp::MenuRow;
    std::vector<MenuRow> controls, system;
    std::vector<recomp::MenuTab> rest;
    recomp::MenuTab game{recomp::layout::kTabGame, {recomp::layout::kGame}},
        display{recomp::layout::kTabDisplay, {recomp::layout::kDisplay}};
    for (recomp::MenuTab &tab : mc.tabs) {
        std::vector<MenuRow> kept;
        for (MenuRow &row : tab.rows) {
            if (row.kind == MenuRow::Action) {
                (std::find(keys.begin(), keys.end(), row.id) != keys.end() ? controls : system).push_back(row);
            } else if (row.kind == MenuRow::ResetOptions) {
                system.push_back(row);
            } else if (row.kind != MenuRow::Page ||
                (row.title != kAudio && row.title != kControls && row.title != kSystem && row.title != kAbsent &&
                    row.title != kPicture)) {
                kept.push_back(row);
            }
        }
        tab.rows = std::move(kept);
        if (tab.name == recomp::layout::kTabGame)
            game.rows = tab.rows;
        else if (tab.name == recomp::layout::kTabDisplay)
            display = tab;
        else
            rest.push_back(tab);
    }
    display.pages.insert(display.pages.begin(), kPicture);
    mc.tabs = {game, display, {kAudio, {kAudio}}, {kControls, {kControls}, controls}, {kSystem, {kSystem}, system}};
    mc.tabs.insert(mc.tabs.end(), rest.begin(), rest.end());
}

// After Tabs, with every row and value, setValue, defaultValue and offered there (the features keep their places):
// Picture size, one row for the two settings picture and integer_scale (the row titled so shows both, Integer scale's
// own is on no tab), and the page Less input lag under Controls. Whoever sets one of the two puts the other off already
// (slug_either.h).
inline void Tidy(recomp::MenuConfig &mc) {
    const auto find = [&](const char *title) {
        return static_cast<size_t>(std::find_if(mc.features.begin(), mc.features.end(),
                                       [&](const recomp::MenuFeature &feature) { return feature.title == title; }) -
            mc.features.begin());
    };
    if (const size_t size = find(SLUG_SIZE), whole = find(SLUG_SIZE_WHOLE);
        size < mc.features.size() && whole < mc.features.size()) {
        mc.features[size].choices = {SLUG_SIZE_NORMAL, SLUG_SIZE_STRETCH, SLUG_SIZE_WHOLE};
        mc.features[whole].category = kAbsent;
        mc.value = [=, value = std::move(mc.value)](size_t at) {
            return at != size ? value(at) : value(size) ? 1 : value(whole) ? 2 : 0;
        };
        mc.setValue = [=, set = std::move(mc.setValue)](size_t at, int v) {
            if (at != size) return set(at, v);
            if (v != 1) set(size, 0);
            set(whole, v == 2);
            if (v == 1) set(size, 1);
        };
        mc.defaultValue = [=, usual = std::move(mc.defaultValue)](
                              size_t at) { return at == size || !usual ? 0 : usual(at); };
        if (mc.offered)
            mc.offered = [=, offered = std::move(mc.offered)](
                             size_t at, int choice) { return at == size || offered(at, choice); };
    }
    bool any = false;
    for (recomp::MenuFeature &feature : mc.features)
        for (const char *title : {SLUG_AHEAD, SLUG_EARLY, SLUG_SOONER, SLUG_LATER})
            if (feature.title == title) feature.category = SLUG_LESS_LAG, any = true;
    if (any) mc.pages.push_back({SLUG_LESS_LAG, kControls, SLUG_LESS_LAG_WORDS, true});
}
} // namespace slug
