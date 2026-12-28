// 60fps or the input lag options, never both: whichever is turned on turns the other off. The one rule for all games'
// menus and the launcher; a game has it by having the rows (60fps shows every picture one later, the options are there
// to take just that away). Stretch to fill ("picture") and Integer scale the same way: one fills the screen at any
// cost, the other keeps every pixel the same size.
#pragma once
#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>
#define SLUG_EITHER_LAG_WORDS " Turns 60fps off."

namespace slug {
inline bool IsLagOption(const std::string &name) {
    return name == "run_ahead" || name == "early_frame" || name == "one_frame_less" || name == "late_reading";
}

inline bool Either(const std::string &a, const std::string &b) {
    if ((a == "picture" && b == "integer_scale") || (b == "picture" && a == "integer_scale")) return true;
    return (a == "fps60" && IsLagOption(b)) || (b == "fps60" && IsLagOption(a));
}

// What goes off when the setting at `at` becomes `value` (list: anything with a name)
template <class List> std::vector<size_t> Others(const List &list, size_t at, int value) {
    std::vector<size_t> off;
    for (size_t i = 0; value && at < list.size() && i < list.size(); i++)
        if (Either(list[at].name, list[i].name)) off.push_back(i);
    return off;
}

// The other of the two is on
template <class List> bool Taken(const List &list, const std::vector<int> &values, size_t at) {
    const std::vector<size_t> others = Others(list, at, 1);
    return std::any_of(others.begin(), others.end(), [&](size_t i) { return i < values.size() && values[i]; });
}

// Both on (a file from before the rule, or changed by hand): 60fps is off, or Integer scale (the picture was the
// stretched one). true: it was so; `at` (if given): which it is
template <class List> bool Settle(const List &list, std::vector<int> &values, size_t *at = nullptr) {
    for (size_t i = 0; i < list.size() && i < values.size(); i++)
        if ((list[i].name == "fps60" || list[i].name == "integer_scale") && values[i] && Taken(list, values, i)) {
            values[i] = 0;
            if (at)
                *at = i;
            else
                Settle(list, values); // Both pairs
            return true;
        }
    return false;
}

// The rows' words, in a game that has both
template <class List> void EitherWords(List &list) {
    if (std::none_of(list.begin(), list.end(), [](const auto &f) { return f.name == "fps60"; })) return;
    for (auto &f : list)
        if (IsLagOption(f.name) && f.description.find(SLUG_EITHER_LAG_WORDS) == std::string::npos)
            f.description += SLUG_EITHER_LAG_WORDS;
}

// For a game's 60fps (3; later 4 and 5): what it asks before it makes a halfway picture or shows one later (the safety
// net: both on all the same), and what it is told round frames of the game that nobody sees (the lag readout's looks):
// it takes no part in them, and has lost nothing after them.
inline bool lagOptionOn = false;
inline void (*sixtyUnseen)(bool) = nullptr;

struct Unseen {
    Unseen() {
        if (sixtyUnseen) sixtyUnseen(true);
    }

    ~Unseen() {
        if (sixtyUnseen) sixtyUnseen(false);
    }
};
} // namespace slug
