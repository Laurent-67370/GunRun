// A question over the tabbed menu: Cancel is chosen at first; Back is Cancel. Continue closes the menu.
#pragma once
#include <functional>
#include <string>
#include <vector>

namespace recomp {
void SlugAsk(const std::string &title, const std::string &text);
bool SlugAsking();
void SlugDrop();  // taken away unanswered: the menu closed over it
int SlugAnswer(); // once: 1 Continue, 2 Cancel, 0 nothing said yet
// Pages a host leads the player to itself (the shaders'): `unlisted` have no row on the page above them; on `list`, a
// long one, Left and Right go ten rows; Back asks `back` first there (true: it has done SlugGo)
void SlugPages(std::vector<std::string> unlisted, const std::string &list, std::function<bool()> back);
void SlugGo(const std::string &page, int row); // That page, on that row, from the next Configure on
const std::string &SlugPage();                 // The page shown now ("": a tab)
} // namespace recomp
