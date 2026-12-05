#include "ImGuiLayer.h"
#include "engine/core/Application.h"
#include "engine/platform/Window.h"

#include "imgui.h"

#ifdef _WIN32
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"
#endif

#ifdef LAEEB_ENABLE_VULKAN
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_vulkan.h"
#include <GLFW/glfw3.h>
#endif

#include <stdexcept>
#include <filesystem>

namespace LAEEB {

ImGuiLayer::ActiveBackend ImGuiLayer::s_Backend = ImGuiLayer::ActiveBackend::None;

#ifdef LAEEB_ENABLE_VULKAN
VkDescriptorPool ImGuiLayer::s_DescriptorPool = VK_NULL_HANDLE;
VkDevice         ImGuiLayer::s_Device         = VK_NULL_HANDLE;
#endif

namespace {
    void ApplyLAEEBTheme() {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

        // Load crisp system UI font (Segoe UI on Windows) for a modern studio look
        const char* fontCandidates[] = {
            "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/arial.ttf"
        };
        for (const char* path : fontCandidates) {
            if (std::filesystem::exists(path)) {
                ImFontConfig cfg;
                cfg.OversampleH = 3;
                cfg.OversampleV = 2;
                cfg.PixelSnapH  = true;
                io.Fonts->AddFontFromFileTTF(path, 16.5f, &cfg);
                break;
            }
        }

        ImGui::StyleColorsDark();
        ImGuiStyle& s = ImGui::GetStyle();

        // Clean geometry & breathable spacing
        s.WindowPadding     = ImVec2(10.0f, 10.0f);
        s.FramePadding      = ImVec2(8.0f, 5.0f);
        s.CellPadding       = ImVec2(6.0f, 4.0f);
        s.ItemSpacing       = ImVec2(8.0f, 6.0f);
        s.ItemInnerSpacing  = ImVec2(6.0f, 4.0f);
        s.IndentSpacing     = 18.0f;
        s.ScrollbarSize     = 12.0f;
        s.GrabMinSize       = 10.0f;

        s.WindowBorderSize  = 1.0f;
        s.ChildBorderSize   = 1.0f;
        s.PopupBorderSize   = 1.0f;
        s.FrameBorderSize   = 1.0f;
        s.TabBorderSize     = 0.0f;

        s.WindowRounding    = 6.0f;
        s.ChildRounding     = 6.0f;
        s.FrameRounding     = 5.0f;
        s.PopupRounding     = 6.0f;
        s.ScrollbarRounding = 8.0f;
        s.GrabRounding      = 4.0f;
        s.TabRounding       = 5.0f;

        // LAEEB Pro Dark Studio Palette (Obsidian surfaces + refined cyan-teal accents)
        ImVec4* c = s.Colors;
        c[ImGuiCol_Text]                  = ImVec4(0.92f, 0.94f, 0.97f, 1.00f);
        c[ImGuiCol_TextDisabled]          = ImVec4(0.50f, 0.55f, 0.63f, 1.00f);
        c[ImGuiCol_WindowBg]              = ImVec4(0.09f, 0.10f, 0.12f, 1.00f);
        c[ImGuiCol_ChildBg]               = ImVec4(0.08f, 0.09f, 0.11f, 1.00f);
        c[ImGuiCol_PopupBg]               = ImVec4(0.11f, 0.12f, 0.15f, 0.98f);
        c[ImGuiCol_Border]                = ImVec4(0.18f, 0.21f, 0.26f, 1.00f);
        c[ImGuiCol_BorderShadow]          = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);

        c[ImGuiCol_FrameBg]               = ImVec4(0.13f, 0.15f, 0.19f, 1.00f);
        c[ImGuiCol_FrameBgHovered]        = ImVec4(0.17f, 0.20f, 0.26f, 1.00f);
        c[ImGuiCol_FrameBgActive]         = ImVec4(0.20f, 0.25f, 0.32f, 1.00f);

        c[ImGuiCol_TitleBg]               = ImVec4(0.07f, 0.08f, 0.10f, 1.00f);
        c[ImGuiCol_TitleBgActive]         = ImVec4(0.10f, 0.12f, 0.15f, 1.00f);
        c[ImGuiCol_TitleBgCollapsed]      = ImVec4(0.07f, 0.08f, 0.10f, 0.75f);
        c[ImGuiCol_MenuBarBg]             = ImVec4(0.07f, 0.08f, 0.10f, 1.00f);

        c[ImGuiCol_ScrollbarBg]           = ImVec4(0.07f, 0.08f, 0.10f, 0.60f);
        c[ImGuiCol_ScrollbarGrab]         = ImVec4(0.22f, 0.25f, 0.31f, 1.00f);
        c[ImGuiCol_ScrollbarGrabHovered]  = ImVec4(0.30f, 0.35f, 0.43f, 1.00f);
        c[ImGuiCol_ScrollbarGrabActive]   = ImVec4(0.20f, 0.64f, 0.84f, 1.00f);

        c[ImGuiCol_CheckMark]             = ImVec4(0.22f, 0.72f, 0.92f, 1.00f);
        c[ImGuiCol_SliderGrab]            = ImVec4(0.20f, 0.64f, 0.84f, 1.00f);
        c[ImGuiCol_SliderGrabActive]      = ImVec4(0.30f, 0.78f, 0.98f, 1.00f);

        c[ImGuiCol_Button]                = ImVec4(0.15f, 0.18f, 0.23f, 1.00f);
        c[ImGuiCol_ButtonHovered]         = ImVec4(0.20f, 0.26f, 0.34f, 1.00f);
        c[ImGuiCol_ButtonActive]          = ImVec4(0.18f, 0.56f, 0.76f, 1.00f);

        c[ImGuiCol_Header]                = ImVec4(0.14f, 0.17f, 0.22f, 1.00f);
        c[ImGuiCol_HeaderHovered]         = ImVec4(0.19f, 0.24f, 0.32f, 1.00f);
        c[ImGuiCol_HeaderActive]          = ImVec4(0.18f, 0.52f, 0.72f, 1.00f);

        c[ImGuiCol_Separator]             = ImVec4(0.18f, 0.21f, 0.26f, 1.00f);
        c[ImGuiCol_SeparatorHovered]      = ImVec4(0.22f, 0.68f, 0.88f, 0.78f);
        c[ImGuiCol_SeparatorActive]       = ImVec4(0.22f, 0.68f, 0.88f, 1.00f);

        c[ImGuiCol_ResizeGrip]            = ImVec4(0.22f, 0.68f, 0.88f, 0.20f);
        c[ImGuiCol_ResizeGripHovered]     = ImVec4(0.22f, 0.68f, 0.88f, 0.67f);
        c[ImGuiCol_ResizeGripActive]      = ImVec4(0.22f, 0.68f, 0.88f, 0.95f);

        c[ImGuiCol_Tab]                   = ImVec4(0.09f, 0.10f, 0.13f, 1.00f);
        c[ImGuiCol_TabHovered]            = ImVec4(0.18f, 0.23f, 0.30f, 1.00f);
        c[ImGuiCol_TabSelected]           = ImVec4(0.14f, 0.18f, 0.24f, 1.00f);
        c[ImGuiCol_TabSelectedOverline]   = ImVec4(0.22f, 0.72f, 0.92f, 1.00f);
        c[ImGuiCol_TabDimmed]             = ImVec4(0.08f, 0.09f, 0.11f, 1.00f);
        c[ImGuiCol_TabDimmedSelected]     = ImVec4(0.12f, 0.14f, 0.18f, 1.00f);

        c[ImGuiCol_DockingPreview]        = ImVec4(0.22f, 0.72f, 0.92f, 0.45f);
        c[ImGuiCol_DockingEmptyBg]        = ImVec4(0.06f, 0.07f, 0.09f, 1.00f);
    }
}

#ifdef _WIN32
void ImGuiLayer::InitDX11(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* context) {
    ApplyLAEEBTheme();
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(device, context);
    s_Backend = ActiveBackend::DX11;
}

void ImGuiLayer::EndDX11() {
    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}
#endif

#ifdef LAEEB_ENABLE_VULKAN
void ImGuiLayer::Init(const ImGuiVulkanInitParams& params) {
    s_Device = params.Device;
    VkDescriptorPoolSize poolSizes[] = {
        { VK_DESCRIPTOR_TYPE_SAMPLER,                1000 },
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1000 },
        { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,          1000 },
        { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,          1000 },
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         1000 },
        { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,         1000 },
    };
    VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    poolInfo.flags         = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    poolInfo.maxSets       = 1000;
    poolInfo.poolSizeCount = static_cast<uint32_t>(sizeof(poolSizes) / sizeof(poolSizes[0]));
    poolInfo.pPoolSizes    = poolSizes;
    if (vkCreateDescriptorPool(params.Device, &poolInfo, nullptr, &s_DescriptorPool) != VK_SUCCESS)
        throw std::runtime_error("ImGuiLayer: failed to create descriptor pool");

    ApplyLAEEBTheme();

    Application& app    = Application::Get();
    GLFWwindow*  window = static_cast<GLFWwindow*>(app.GetWindow().GetNativeWindow());

    ImGui_ImplGlfw_InitForVulkan(window, true);

    ImGui_ImplVulkan_InitInfo initInfo{};
    initInfo.ApiVersion      = VK_API_VERSION_1_2;
    initInfo.Instance        = params.Instance;
    initInfo.PhysicalDevice  = params.PhysicalDevice;
    initInfo.Device          = params.Device;
    initInfo.QueueFamily     = params.QueueFamily;
    initInfo.Queue           = params.GraphicsQueue;
    initInfo.DescriptorPool  = s_DescriptorPool;
    initInfo.MinImageCount   = params.MinImageCount;
    initInfo.ImageCount      = params.ImageCount;
    initInfo.PipelineInfoMain.RenderPass  = params.RenderPass;
    initInfo.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    ImGui_ImplVulkan_Init(&initInfo);
    s_Backend = ActiveBackend::Vulkan;
}

void ImGuiLayer::End(VkCommandBuffer cmd) {
    ImGui::Render();
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmd);
}
#endif

void ImGuiLayer::Begin() {
#ifdef _WIN32
    if (s_Backend == ActiveBackend::DX11) {
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        return;
    }
#endif
#ifdef LAEEB_ENABLE_VULKAN
    if (s_Backend == ActiveBackend::Vulkan) {
        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        return;
    }
#endif
}

void ImGuiLayer::Shutdown() {
#ifdef _WIN32
    if (s_Backend == ActiveBackend::DX11) {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        s_Backend = ActiveBackend::None;
        return;
    }
#endif
#ifdef LAEEB_ENABLE_VULKAN
    if (s_Backend == ActiveBackend::Vulkan) {
        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        if (s_DescriptorPool) vkDestroyDescriptorPool(s_Device, s_DescriptorPool, nullptr);
        s_DescriptorPool = VK_NULL_HANDLE;
        s_Device         = VK_NULL_HANDLE;
        s_Backend        = ActiveBackend::None;
    }
#endif
}

} // namespace LAEEB
