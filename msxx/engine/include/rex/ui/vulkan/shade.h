// What d3d12_shade.h does, with Vulkan: RetroArch shaders (.slangp) over the finished picture, through librashader (librashader.dll,
// librashader.so) beside the program, and the picture round the game (shades.h). Fails softly: without it, or with a shader that
// cannot be read, the picture is drawn as always and the log says why. Everything here on the thread that paints.
#pragma once
#include <cstdint>
#include <memory>

#include <rex/ui/vulkan/device.h>

namespace rex::ui::vulkan {
class VulkanShade {
 public:
  // image_layout: one sampled image at binding 0 for the fragment shader
  VulkanShade(const VulkanDevice* device, VkDescriptorSetLayout image_layout);
  ~VulkanShade();  // (when the graphics card is done with everything)

  // Outside a render pass. The guest picture (shader read only layout) through the shader, width x height large. What comes back is
  // to be drawn in the guest picture's place; null: no shader, draw the guest picture.
  VkDescriptorSet Draw(VkCommandBuffer list, VkImage guest, uint32_t guest_width, uint32_t guest_height, uint32_t width,
                       uint32_t height, uint64_t submission, uint64_t completed);
  // Outside a render pass: takes a new layer to the graphics card, and notes where the game's picture is in the window.
  void Upload(VkCommandBuffer list, uint32_t width, uint32_t height, int32_t x, int32_t y, uint32_t picture_width,
              uint32_t picture_height, uint64_t submission, uint64_t completed);
  // Inside the window's render pass: the layer over the picture
  void Layer(VkCommandBuffer list, VkRenderPass pass, uint32_t width, uint32_t height, uint64_t submission);
  // After the render pass, tests: the whole window as it is now (in `layout` before and after)
  void Copy(VkCommandBuffer list, VkImage window, VkFormat format, uint32_t width, uint32_t height, uint64_t submission,
            VkImageLayout layout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
  bool WantsPicture() const;
  void TakePicture();  // (after the graphics card has done it)

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
}  // namespace rex::ui::vulkan
