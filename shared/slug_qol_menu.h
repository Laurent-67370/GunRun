/* Rows of 1, 2 and X's menu for the comforts (slug_qol.h), told to recomp::MenuConfig like the training rows */
#pragma once
#include "menu.h"

namespace slug {
void AddQolRows(recomp::MenuConfig &mc); /* Before AddTrainingRows */
void ResetQol();                         /* With Chosen::ResetOptions */
} // namespace slug
