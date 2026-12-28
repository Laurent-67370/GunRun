/* Training rows in the menu of 3, 4 and 5 (recomp::MenuConfig), for 1, 2 and X.
 * AddTrainingRows: after mc.features / value / setValue / defaultValue are filled, before layout::Tabbed.
 * TrainingCommand: a chosen command row (Chosen::Command, its id); false when it isn't one of these.
 * ResetTraining: with Chosen::ResetOptions. */
#pragma once
#include "menu.h"

namespace slug {
void AddTrainingRows(recomp::MenuConfig &mc);
bool TrainingCommand(int id);
void ResetTraining();
} // namespace slug
