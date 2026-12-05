#include "OffscreenViewport.h"
#include "engine/core/Log.h"

#include <backends/imgui_impl_vulkan.h>
#include <stdexcept>

namespace LAEEB {

// ---------------------------------------------------------------------------
OffscreenViewport::OffscreenViewport(VkPhysicalDevice physDevice, VkDevice device, VkFormat format)
    : m_PhysDevice(physDevice), m_Device(device) {
    m_Target.Format = format;
    CreateRenderPass();
}

OffscreenViewport::~OffscreenViewport() {
    Destroy();
    if (m_Target.RenderPass != VK_NULL_HANDLE) {
        vkDestroyRenderPass(m_Device, m_Target.RenderPass, nullptr);
        m_Target.RenderPass = VK_NULL_HANDLE;
    }
}

// ---------------------------------------------------------------------------
void OffscreenViewport::CreateRenderPass() {
    // Color attachment: clear on load, transition to SHADER_READ_ONLY for ImGui sampling.
    VkAttachmentDescription color{};
    color.format         = m_Target.Format;
    color.samples        = VK_SAMPLE_COUNT_1_BIT;
    color.loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
    color.stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color.initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
    color.finalLayout    = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    VkAttachmentReference ref{ 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    VkAttachmentDescription depth{};
    depth.format = VK_FORMAT_D32_SFLOAT;
    depth.samples = VK_SAMPLE_COUNT_1_BIT;
    depth.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depth.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depth.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    VkAttachmentReference depthRef{1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint    = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments    = &ref;
    subpass.pDepthStencilAttachment = &depthRef;

    // Two dependencies: external → subpass (write) and subpass → external (read by shader)
    VkSubpassDependency deps[2]{};
    deps[0].srcSubpass    = VK_SUBPASS_EXTERNAL;
    deps[0].dstSubpass    = 0;
    deps[0].srcStageMask  = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    deps[0].dstStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    deps[0].srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
    deps[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    deps[0].dstStageMask |= VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    deps[0].dstAccessMask |= VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    deps[0].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

    deps[1].srcSubpass    = 0;
    deps[1].dstSubpass    = VK_SUBPASS_EXTERNAL;
    deps[1].srcStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    deps[1].dstStageMask  = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    deps[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    deps[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    deps[1].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

    VkRenderPassCreateInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    VkAttachmentDescription attachments[] = {color, depth};
    info.attachmentCount = 2;
    info.pAttachments    = attachments;
    info.subpassCount    = 1;
    info.pSubpasses      = &subpass;
    info.dependencyCount = 2;
    info.pDependencies   = deps;

    if (vkCreateRenderPass(m_Device, &info, nullptr, &m_Target.RenderPass) != VK_SUCCESS)
        throw std::runtime_error("OffscreenViewport: failed to create render pass");
    m_RenderPassCreated = true;
}

// ---------------------------------------------------------------------------
uint32_t OffscreenViewport::FindMemoryType(uint32_t typeBits, VkMemoryPropertyFlags props) const {
    VkPhysicalDeviceMemoryProperties memProps;
    vkGetPhysicalDeviceMemoryProperties(m_PhysDevice, &memProps);
    for (uint32_t i = 0; i < memProps.memoryTypeCount; ++i)
        if ((typeBits & (1u << i)) && (memProps.memoryTypes[i].propertyFlags & props) == props)
            return i;
    throw std::runtime_error("OffscreenViewport: no suitable memory type");
}

// ---------------------------------------------------------------------------
void OffscreenViewport::CreateImage() {
    // Color image
    VkImageCreateInfo imgInfo{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    imgInfo.imageType   = VK_IMAGE_TYPE_2D;
    imgInfo.format      = m_Target.Format;
    imgInfo.extent      = { m_Target.Width, m_Target.Height, 1 };
    imgInfo.mipLevels   = 1;
    imgInfo.arrayLayers = 1;
    imgInfo.samples     = VK_SAMPLE_COUNT_1_BIT;
    imgInfo.tiling      = VK_IMAGE_TILING_OPTIMAL;
    imgInfo.usage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    imgInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imgInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    if (vkCreateImage(m_Device, &imgInfo, nullptr, &m_Target.Image) != VK_SUCCESS)
        throw std::runtime_error("OffscreenViewport: failed to create image");

    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(m_Device, m_Target.Image, &req);
    VkMemoryAllocateInfo allocInfo{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocInfo.allocationSize  = req.size;
    allocInfo.memoryTypeIndex = FindMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (vkAllocateMemory(m_Device, &allocInfo, nullptr, &m_Target.Memory) != VK_SUCCESS)
        throw std::runtime_error("OffscreenViewport: failed to allocate image memory");
    vkBindImageMemory(m_Device, m_Target.Image, m_Target.Memory, 0);

    // Image view
    VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    viewInfo.image            = m_Target.Image;
    viewInfo.viewType         = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format           = m_Target.Format;
    viewInfo.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    if (vkCreateImageView(m_Device, &viewInfo, nullptr, &m_Target.View) != VK_SUCCESS)
        throw std::runtime_error("OffscreenViewport: failed to create image view");
    imgInfo.format = VK_FORMAT_D32_SFLOAT;
    imgInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    if (vkCreateImage(m_Device, &imgInfo, nullptr, &m_Target.DepthImage) != VK_SUCCESS)
        throw std::runtime_error("Failed to create viewport depth image");
    vkGetImageMemoryRequirements(m_Device, m_Target.DepthImage, &req);
    allocInfo.allocationSize = req.size;
    allocInfo.memoryTypeIndex = FindMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (vkAllocateMemory(m_Device, &allocInfo, nullptr, &m_Target.DepthMemory) != VK_SUCCESS)
        throw std::runtime_error("Failed to allocate viewport depth memory");
    vkBindImageMemory(m_Device, m_Target.DepthImage, m_Target.DepthMemory, 0);
    viewInfo.image = m_Target.DepthImage;
    viewInfo.format = VK_FORMAT_D32_SFLOAT;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    if (vkCreateImageView(m_Device, &viewInfo, nullptr, &m_Target.DepthView) != VK_SUCCESS)
        throw std::runtime_error("Failed to create viewport depth view");
}

// ---------------------------------------------------------------------------
void OffscreenViewport::CreateSampler() {
    VkSamplerCreateInfo info{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    info.magFilter     = VK_FILTER_LINEAR;
    info.minFilter     = VK_FILTER_LINEAR;
    info.mipmapMode    = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    info.addressModeU  = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.addressModeV  = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.addressModeW  = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.maxAnisotropy = 1.0f;
    info.borderColor   = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
    info.maxLod        = 1.0f;
    if (vkCreateSampler(m_Device, &info, nullptr, &m_Target.Sampler) != VK_SUCCESS)
        throw std::runtime_error("OffscreenViewport: failed to create sampler");
}

// ---------------------------------------------------------------------------
void OffscreenViewport::CreateFramebuffer() {
    VkImageView attachments[] = { m_Target.View, m_Target.DepthView };
    VkFramebufferCreateInfo info{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
    info.renderPass      = m_Target.RenderPass;
    info.attachmentCount = 2;
    info.pAttachments    = attachments;
    info.width           = m_Target.Width;
    info.height          = m_Target.Height;
    info.layers          = 1;
    if (vkCreateFramebuffer(m_Device, &info, nullptr, &m_Target.Framebuffer) != VK_SUCCESS)
        throw std::runtime_error("OffscreenViewport: failed to create framebuffer");
}

// ---------------------------------------------------------------------------
void OffscreenViewport::Destroy() {
    // Must not destroy while GPU is busy — caller must ensure vkDeviceWaitIdle before resize.
    if (m_Target.ImGuiTexID != VK_NULL_HANDLE) {
        ImGui_ImplVulkan_RemoveTexture(m_Target.ImGuiTexID);
        m_Target.ImGuiTexID = VK_NULL_HANDLE;
        m_ImGuiRegistered   = false;
    }
    if (m_Target.Framebuffer) { vkDestroyFramebuffer(m_Device, m_Target.Framebuffer, nullptr); m_Target.Framebuffer = VK_NULL_HANDLE; }
    if (m_Target.DepthView) { vkDestroyImageView(m_Device, m_Target.DepthView, nullptr); m_Target.DepthView = VK_NULL_HANDLE; }
    if (m_Target.DepthImage) { vkDestroyImage(m_Device, m_Target.DepthImage, nullptr); m_Target.DepthImage = VK_NULL_HANDLE; }
    if (m_Target.DepthMemory) { vkFreeMemory(m_Device, m_Target.DepthMemory, nullptr); m_Target.DepthMemory = VK_NULL_HANDLE; }
    if (m_Target.View)        { vkDestroyImageView(m_Device, m_Target.View, nullptr);            m_Target.View = VK_NULL_HANDLE; }
    if (m_Target.Image)       { vkDestroyImage(m_Device, m_Target.Image, nullptr);               m_Target.Image = VK_NULL_HANDLE; }
    if (m_Target.Memory)      { vkFreeMemory(m_Device, m_Target.Memory, nullptr);                m_Target.Memory = VK_NULL_HANDLE; }
    if (m_Target.Sampler)     { vkDestroySampler(m_Device, m_Target.Sampler, nullptr);           m_Target.Sampler = VK_NULL_HANDLE; }
}

// ---------------------------------------------------------------------------
void OffscreenViewport::Resize(uint32_t width, uint32_t height) {
    if (width == 0 || height == 0) return;
    if (m_Target.Width == width && m_Target.Height == height && m_Target.Image != VK_NULL_HANDLE) return;

    // GPU must be idle before destroying existing resources.
    vkDeviceWaitIdle(m_Device);
    Destroy();

    m_Target.Width  = width;
    m_Target.Height = height;
    CreateImage();
    CreateSampler();
    CreateFramebuffer();

    LAEEB_LOG_INFO("OffscreenViewport resized to ", width, "x", height);
}

// ---------------------------------------------------------------------------
void OffscreenViewport::RegisterWithImGui() {
    if (m_ImGuiRegistered || m_Target.Sampler == VK_NULL_HANDLE || m_Target.View == VK_NULL_HANDLE)
        return;

    m_Target.ImGuiTexID = ImGui_ImplVulkan_AddTexture(
        m_Target.Sampler, m_Target.View, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    m_ImGuiRegistered = true;
    LAEEB_LOG_INFO("OffscreenViewport registered with ImGui.");
}

} // namespace LAEEB
