// The order and the small headings of the Display settings, the same in the launcher and in the menus of all the games.
#pragma once
#include <string>

namespace slug {
struct DisplayRow {
    const char *title;
    int part; // 0: above the first heading
};

constexpr const char *kDisplayParts[] = {"", "Picture", "Look", "On-screen info", "CRT"};
constexpr DisplayRow kDisplayRows[] = {{"Preset", 0}, {"Screen shape", 1}, {"Play area", 1}, {"Picture size", 1},
    {"Overscan", 1}, {"Full screen", 1}, {"60fps", 1}, {"Shader", 2}, {"Graphics driver", 2},
    {"Shader list", 2}, {"Border", 2}, {"HDR", 2}, {"HDR settings", 2}, {"Brighter picture", 2}, {"Arcade black bars", 2},
    {"Screen flashes", 2},
    {"Boss health bar", 3}, {"FPS counter", 3}, {"Input lag readout", 3}, {"Overlay opacity", 3},
    {"CRT output (experimental)", 4}, {"CRT type", 4}, {"CRT screen", 4}};

// Its place in the list, or -1: a row without a place stays behind the one before it
inline int DisplayPlace(const std::string &title) {
    int at = 0;
    for (const DisplayRow &row : kDisplayRows) {
        if (title == row.title) return at;
        at++;
    }
    return -1;
}

// rows: all of the Display page's. Sorts them and puts the heading on the first of each part. A title of "\n" stays last
// (Reset all).
template <typename Rows, typename TitleOf> void DisplayOrder(Rows &rows, TitleOf titleOf) {
    Rows sorted;
    const int count = static_cast<int>(sizeof kDisplayRows / sizeof *kDisplayRows);
    int part = 0;
    for (int place = -1; place <= count; place++) {
        int now = -1;
        for (auto &row : rows) {
            const std::string title = titleOf(row);
            if (const int its = title == "\n" ? count : DisplayPlace(title); its >= 0) now = its;
            if (now != place) continue;
            sorted.push_back(row);
            sorted.back().heading = "";
            if (place >= 0 && place < count && kDisplayRows[place].part != part) {
                part = kDisplayRows[place].part;
                sorted.back().heading = kDisplayParts[part];
            }
        }
    }
    rows = sorted;
}
} // namespace slug
