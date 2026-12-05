#pragma once

#include <cstdint>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#endif

#ifdef LAEEB_ENABLE_VULKAN
#include <vulkan/vulkan.h>
#endif

namespace LAEEB {

#ifdef LAEEB_ENABLE_VULKAN
    struct ImGuiVulkanInitParams {
        VkInstance       Instance        = VK_NULL_HANDLE;
        VkPhysicalDevice PhysicalDevice  = VK_NULL_HANDLE;
        VkDevice         Device          = VK_NULL_HANDLE;
        VkQueue          GraphicsQueue   = VK_NULL_HANDLE;
        uint32_t         QueueFamily     = 0;
        VkRenderPass     RenderPass      = VK_NULL_HANDLE;
        uint32_t         ImageCount      = 2;
        uint32_t         MinImageCount   = 2;
    };
#endif

    class ImGuiLayer {
    public:
#ifdef _WIN32
        static void InitDX11(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* context);
        static void EndDX11();
#endif
#ifdef LAEEB_ENABLE_VULKAN
        static void Init(const ImGuiVulkanInitParams& params);
        static void End(VkCommandBuffer cmd);
#endif
        static void Shutdown();
        static void Begin();

    private:
        enum class ActiveBackend { None, DX11, Vulkan };
        static ActiveBackend s_Backend;
#ifdef LAEEB_ENABLE_VULKAN
        static VkDescriptorPool s_DescriptorPool;
        static VkDevice s_Device;
#endif
    };

} // namespace LAEEB
