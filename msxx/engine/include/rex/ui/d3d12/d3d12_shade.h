// RetroArch shaders (.slangp) over the finished picture, through librashader.dll beside the program (loaded only when a
// shader is chosen: shades.h). Fails softly: without it, or with a shader that cannot be read, the picture is
// drawn as always and the log says why.
#pragma once
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <rex/ui/d3d12/d3d12_api.h>

namespace rex::ui::d3d12 {
class D3D12Shade {
 public:
  D3D12Shade();
  ~D3D12Shade();
  // The guest picture (R10G10B10A2, pixel shader resource state) through the shader, laid over the back buffer (render
  // target state before and after) at x, y, width x height. True: drawn, and the command list's state has changed.
  bool Draw(ID3D12Device* device, ID3D12CommandQueue* queue, ID3D12GraphicsCommandList* list, ID3D12Resource* guest, ID3D12Resource* back,
            int32_t x, int32_t y, uint32_t width, uint32_t height, uint64_t submission, uint64_t completed);
  // The picture round the game (shades.h), over the back buffer (render target state) of width x height; the game's own picture is
  // at x, y. True: drawn, and the command list's state has changed.
  bool Layer(ID3D12Device* device, ID3D12GraphicsCommandList* list, D3D12_CPU_DESCRIPTOR_HANDLE target, uint32_t width, uint32_t height,
             int32_t x, int32_t y, uint32_t picture_width, uint32_t picture_height, uint64_t submission, uint64_t completed);
  // After the list has been executed and everything is done: a picture asked for with Capture is taken.
  void Copy(ID3D12Device* device, ID3D12GraphicsCommandList* list, ID3D12Resource* back);  // tests: the whole window as it is now (render target state)
  bool WantsPicture() const;
  void TakePicture();

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
}  // namespace rex::ui::d3d12

namespace rex::ui {
// Tests: the next shaded picture (R8 G8 B8 X8), waiting up to 5 s. False: no shader drew.
bool CaptureShaded(std::vector<uint8_t>& pixels, uint32_t& width, uint32_t& height);
}  // namespace rex::ui
