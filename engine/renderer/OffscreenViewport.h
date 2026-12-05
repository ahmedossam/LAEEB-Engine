#pragma once

#include <vulkan/vulkan.h>
#include <cstdint>

namespace LAEEB {

/// A single-image GPU render target for the 3D scene viewport.
/// SceneRenderer draws into this; ImGui reads it as a sampled texture.
struct OffscreenTarget {
    uint32_t       Width  = 0;
    uint32_t       Height = 0;
    VkFormat       Format = VK_FORMAT_B8G8R8A8_UNORM;

    VkImage        Image      = VK_NULL_HANDLE;
    VkDeviceMemory Memory     = VK_NULL_HANDLE;
    VkImageView    View       = VK_NULL_HANDLE;
    VkSampler      Sampler    = VK_NULL_HANDLE;
    VkFramebuffer  Framebuffer = VK_NULL_HANDLE;
    VkRenderPass   RenderPass = VK_NULL_HANDLE;

    /// Opaque handle returned by ImGui_ImplVulkan_AddTexture — use as ImGui::Image() id.
    VkDescriptorSet ImGuiTexID = VK_NULL_HANDLE;
    VkImage DepthImage = VK_NULL_HANDLE;
    VkDeviceMemory DepthMemory = VK_NULL_HANDLE;
    VkImageView DepthView = VK_NULL_HANDLE;
};

/// Manages creation, resizing, and destruction of an OffscreenTarget.
class OffscreenViewport {
public:
    OffscreenViewport(VkPhysicalDevice physDevice, VkDevice device, VkFormat format);
    ~OffscreenViewport();

    OffscreenViewport(const OffscreenViewport&) = delete;
    OffscreenViewport& operator=(const OffscreenViewport&) = delete;

    /// Create or recreate the target at the given resolution.
    void Resize(uint32_t width, uint32_t height);

    /// Call after ImGuiLayer is initialized, so ImGui_ImplVulkan_AddTexture is valid.
    void RegisterWithImGui();

    const OffscreenTarget& Get() const { return m_Target; }
    bool IsValid() const { return m_Target.Image != VK_NULL_HANDLE; }

private:
    void CreateRenderPass();
    void CreateImage();
    void CreateSampler();
    void CreateFramebuffer();
    void Destroy();

    uint32_t FindMemoryType(uint32_t typeBits, VkMemoryPropertyFlags props) const;

    VkPhysicalDevice m_PhysDevice = VK_NULL_HANDLE;
    VkDevice         m_Device     = VK_NULL_HANDLE;
    OffscreenTarget  m_Target;
    bool             m_RenderPassCreated = false;
    bool             m_ImGuiRegistered   = false;
};

} // namespace LAEEB
