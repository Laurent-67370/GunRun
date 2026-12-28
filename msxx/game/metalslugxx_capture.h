// Video, the last 30 seconds and screenshots: the recorder of the other games (../capture/slug_capture.*), fed with the
// finished 1280 x 720 picture (no shader, menu or counter in it) and the sound before volume and filters.
#pragma once
#include <functional>
#include <memory>
namespace rex { class Runtime; }
namespace rex::ui { class ImGuiDialog; class ImGuiDrawer; }
namespace metalslugxx {
void StartCapture(std::function<rex::Runtime*()> runtime, std::function<void(std::function<void()>)> ui, rex::ui::ImGuiDrawer* drawer);
void CaptureStep();   // the game's thread, at every picture
void CaptureKeys();   // F12 screenshot, Alt+F12 video, Alt+Shift+F12 the last 30 seconds
void CaptureVideo();
void CaptureLast();
void CaptureShot();
void CaptureFolder();
bool CaptureRecording();
void EndCapture();
}  // namespace metalslugxx
