// What d3d12_hdr.h does, with Vulkan: the finished picture as HDR10. Here the presenter's own swapchain is the HDR10 one, so there is
// one device, one surface and one swapchain, and nothing is read back. The picture (with the border) and the menu are drawn into two
// images of this class, as large as the window; the last pass turns both into the window's numbers (hdr_vk.frag = hdr/hdr.hlsl).
// Off: only Wanted() is asked. Everything here on the thread that paints or, while nothing is painted, on the window's.
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <rex/ui/vulkan/device.h>

namespace rex::ui::vulkan {
class VulkanHdr {
 public:
  static constexpr VkFormat kPaintFormat = VK_FORMAT_B8G8R8A8_UNORM;  // what the picture and the menu are drawn in, HDR or not
  // image_layout: one sampled image at binding 0 for the fragment shader
  VulkanHdr(const VulkanDevice* device, VkDescriptorSetLayout image_layout);
  ~VulkanHdr();  // (when the graphics card is done with everything)

  // For every picture: whether the window should be in HDR. When this isn't IsOpen(), the swapchain is to be made anew. Costs next
  // to nothing; while HDR is on but not offered, the surface is asked again every three seconds.
  bool Wanted(VkSurfaceKHR surface);
  bool IsOpen() const;

  // Making the swapchain. Pick: the surface's HDR10 format, if HDR is on and it is offered; false: `format` is left alone.
  bool Pick(VkPhysicalDevice card, const std::vector<VkSurfaceFormatKHR>& formats, VkSurfaceFormatKHR& format);
  bool Picked() const;           // the swapchain was made with it
  // The images, for a swapchain with that format. `dependencies` are the ones of the presenter's own render pass: Vulkan calls two
  // passes alike only if these are the same too. False: Refuse was called, make a normal swapchain.
  bool Open(uint32_t width, uint32_t height, VkFormat window_format, const VkSubpassDependency (&dependencies)[2]);
  void Refuse(const char* why);  // not again until the player switches HDR off and on
  void Close();                  // (nothing of it is in use any more)
  VkRenderPass window_pass() const;  // the framebuffers of the swapchain's images are made with it

  // Painting, in this order. BeginPicture outside a pass: `begin` gets the pass and the framebuffer for the picture (cleared to black).
  // It is like the presenter's pass, so every pipeline made for that one goes on working.
  void BeginPicture(VkCommandBuffer list, VkRenderPassBeginInfo& begin);
  void BeginMenu(VkCommandBuffer list);  // outside a pass: begins the menu's, on an empty layer; the caller ends it
  VkImage picture() const;               // in VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL until Convert
  // Outside a pass: both into the window's image, which is ready to be shown then.
  void Convert(VkCommandBuffer list, VkSwapchainKHR swapchain, VkImage window, VkFramebuffer framebuffer);
  // Tests (CaptureHdr; the swapchain has to be readable): Convert has put a copy aside; when the card is done, it is written
  bool WantsFile() const;
  void WriteFile();

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
}  // namespace rex::ui::vulkan

namespace rex::ui {
std::string HdrTrouble();  // for the menu's row: why the picture is the normal one though HDR is on; "" = it is shown, or off
bool HdrShown();
// Tests: the next picture as the surface got it (HDR10, red lowest), waiting up to 5 s
bool CaptureHdr(std::string file);
}  // namespace rex::ui
