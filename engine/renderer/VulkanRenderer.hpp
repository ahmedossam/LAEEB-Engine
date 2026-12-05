#pragma once

#include <vulkan/vulkan.h>
#include "GpuSimulation.hpp"
#include "AsyncCompute.hpp"
#include "GpuParticleCulling.hpp"
#include "GpuRadixSort.hpp"
#include "HierarchicalPrefixScan.hpp"
#include "GpuPyroCoupling.hpp"
#include "MaterialDescriptorPool.hpp"

#include <cstdint>
#include <memory>
#include <vector>

struct GLFWwindow;

namespace engine::renderer {

class VulkanRenderer {
public:
    explicit VulkanRenderer(GLFWwindow* window);
    ~VulkanRenderer();

    VulkanRenderer(const VulkanRenderer&) = delete;
    VulkanRenderer& operator=(const VulkanRenderer&) = delete;

    void beginFrame();
    void drawParticles();
    void drawPyroVolume();
    void endFrame();
    void resize();

    void beginSwapchainRenderPass();
    void endSwapchainRenderPass();

    // Accessors for external systems (ImGui, SceneRenderer)
    VkInstance       GetInstance()       const { return instance_; }
    VkPhysicalDevice GetPhysicalDevice() const { return physicalDevice_; }
    VkDevice         GetDevice()         const { return device_; }
    VkQueue          GetGraphicsQueue()  const { return graphicsQueue_; }
    VkRenderPass     GetRenderPass()     const { return renderPass_; }
    VkFormat         GetSwapchainFormat() const { return swapchainFormat_; }
    uint32_t         GetImageCount()     const { return static_cast<uint32_t>(swapchainImages_.size()); }
    uint32_t         GetQueueFamily()    const;
    VkCommandBuffer  GetCurrentCommandBuffer() const;
    VkExtent2D       GetSwapchainExtent() const { return swapchainExtent_; }

private:
    struct QueueFamilies {
        std::uint32_t graphics = UINT32_MAX;
        std::uint32_t present = UINT32_MAX;
        std::uint32_t compute = UINT32_MAX;
        [[nodiscard]] bool complete() const { return graphics != UINT32_MAX && present != UINT32_MAX; }
    };

    void createInstance();
    void createSurface();
    void pickPhysicalDevice();
    void createDevice();
    void createSwapchain();
    void createImageViews();
    void createRenderPass();
    void createFramebuffers();
    void createCommandPool();
    void createCommandBuffers();
    void createSyncObjects();
    void cleanupSwapchain();
    void recreateSwapchain();
    QueueFamilies findQueueFamilies(VkPhysicalDevice device) const;
    VkSurfaceFormatKHR chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats) const;
    VkPresentModeKHR choosePresentMode(const std::vector<VkPresentModeKHR>& modes) const;
    VkExtent2D chooseExtent(const VkSurfaceCapabilitiesKHR& capabilities) const;

    GLFWwindow* window_ = nullptr;
    VkInstance instance_ = VK_NULL_HANDLE;
    VkSurfaceKHR surface_ = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
    VkDevice device_ = VK_NULL_HANDLE;
    VkQueue graphicsQueue_ = VK_NULL_HANDLE;
    VkQueue presentQueue_ = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain_ = VK_NULL_HANDLE;
    VkFormat swapchainFormat_ = VK_FORMAT_UNDEFINED;
    VkExtent2D swapchainExtent_{};
    std::vector<VkImage> swapchainImages_;
    std::vector<VkImageView> swapchainImageViews_;
    VkRenderPass renderPass_ = VK_NULL_HANDLE;
    std::vector<VkFramebuffer> framebuffers_;
    VkCommandPool commandPool_ = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> commandBuffers_;
    std::vector<VkSemaphore> imageAvailableSemaphores_;
    std::vector<VkSemaphore> renderFinishedSemaphores_;
    std::vector<VkFence> inFlightFences_;
    std::vector<VkFence> imagesInFlight_;
    std::uint32_t currentFrame_ = 0;
    std::uint32_t imageIndex_ = 0;
    std::unique_ptr<GpuSimulation> gpuSimulation_;
    std::unique_ptr<AsyncComputeContext> asyncCompute_;
    std::unique_ptr<GpuParticleCulling> particleCulling_;
    std::unique_ptr<GpuRadixSort> radixSort_;
    std::unique_ptr<HierarchicalPrefixScan> hierarchicalScan_;
    std::unique_ptr<GpuPyroCoupling> pyroCoupling_;
    std::unique_ptr<MaterialDescriptorPool> materialDescriptorPool_;
    std::unique_ptr<MaterialPipelineCache> materialPipelineCache_;
    bool frameActive_ = false;
    bool renderPassActive_ = false;
    VkBuffer particleBuffer_ = VK_NULL_HANDLE;
    VkBuffer visibleParticleIdsBuffer_ = VK_NULL_HANDLE;
    VkBuffer visibleParticleCountBuffer_ = VK_NULL_HANDLE;
    VkImageView hizDepthView_ = VK_NULL_HANDLE;
    VkSampler hizDepthSampler_ = VK_NULL_HANDLE;

    static constexpr std::uint32_t maxFramesInFlight_ = 2;
};

} // namespace engine::renderer
