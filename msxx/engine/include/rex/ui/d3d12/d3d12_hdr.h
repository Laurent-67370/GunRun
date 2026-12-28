// HDR for the finished picture: turned into HDR10 numbers here, read back and shown by the Vulkan presenter all the
// games share (src/ui/hdr/slug_hdr.h). Off (--hdr=false): nothing of this is used, not even the Vulkan library.
#pragma once
#include <cstdint>
#include <memory>
#include <string>

#include <rex/ui/d3d12/d3d12_api.h>

namespace rex::ui::d3d12 {
class D3D12Hdr {
 public:
  D3D12Hdr();
  ~D3D12Hdr();
  // The picture is to be shown in HDR: switched on, the screen offers it and it has not failed. Costs little; asked for
  // every picture (Windows' own HDR switch is looked at every few seconds).
  bool Wanted(void* window);
  // The window is this one's from now on (nothing of DXGI's may be on it). False: it can't, and Wanted says no then.
  bool Open(void* window);
  void Close();
  bool IsOpen() const;
  bool Lost() const;  // the screen went or HDR was switched off
  // The menu's layer for this picture, empty: drawn to instead of the picture's buffer. Null: could not be made.
  bool BeginMenu(ID3D12Device* device, ID3D12GraphicsCommandList* list, uint32_t width, uint32_t height, DXGI_FORMAT format,
                 D3D12_CPU_DESCRIPTOR_HANDLE& target);
  // `back` (render target state before, present state after) and the menu, if there was one, as HDR10 into the buffer.
  bool Convert(ID3D12Device* device, ID3D12GraphicsCommandList* list, ID3D12Resource* back, uint32_t width, uint32_t height);
  // After the list is done: shown.
  void Show();

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
}  // namespace rex::ui::d3d12

namespace rex::ui {
std::string HdrTrouble();  // for the menu's row: why the picture is the normal one though HDR is on; "" = it is shown, or off
bool HdrShown();
// Tests: the next picture as the surface got it (HDR10, red lowest), waiting up to 5 s
bool CaptureHdr(std::string file);
}  // namespace rex::ui
