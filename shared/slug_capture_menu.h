/* Rows of 1, 2 and X's menu for slug_capture12.h, told to recomp::MenuConfig like the training rows */
#pragma once
#include "menu.h"

namespace slug {
void AddCaptureRows(recomp::MenuConfig &mc); /* Before AddTrainingRows */
int CaptureCommand(int id);                  /* 0 not one of them, 1 done and the menu closes, 2 done and it stays */
bool CaptureRowsOld();                       /* The runs' names have changed since: the menu is made again */
void ResetCapture();
} // namespace slug

namespace port {
class Hud;
}

void CaptureOverlay(port::Hud &hud); /* The signs over the picture */
