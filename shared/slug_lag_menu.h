/* Rows of 1, 2 and X's menu for less input lag and its readout (slug_lag.h) */
#pragma once
#include "menu.h"

namespace slug {
void AddLagRows(recomp::MenuConfig &mc); /* Before AddTrainingRows */
void ResetLag();                         /* With Chosen::ResetOptions */
} // namespace slug
