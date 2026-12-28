// What the game deletes because it has gone past the OLD left edge goes on in the added strip until it has left the
// wide picture too (3, 4 and 5, Extended with the full width only). Drawing only: the game's memory is read, never
// written. These calls stand where the game's own code passes; leavers.inc (read by the drawing, shared.cpp) has the
// rest.
#pragma once
#include <cstdint>

namespace leavers {
extern bool on; // wide, Extended, the full width: else nothing here does anything

// An object puts a drawing into the list; an off-screen test turns one down; one is deleted; one tries what it hits
enum Place { Store, Reject, Free, Attack };

void at(Place place, const void *board, const uint32_t *a);
// The column preclip::observe has just kept is of the list's entry at a2
void column(uint32_t a2);
} // namespace leavers
