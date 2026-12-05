#include "VulkanRenderer.hpp"
#include "engine/platform/ImGuiLayer.h"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <set>
#include <string>
#include <stdexcept>

namespace engine::renderer {

namespace {
constexpr const char* deviceExtensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
}

VulkanRenderer::VulkanRenderer(GLFWwindow* window) : window_(window) {
    if (!window_) throw std::invalid_argument("VulkanRenderer requires a valid window");
    createInstance();
    createSurface();
    pickPhysicalDevice();
    createDevice();
    const auto queueFamilies = findQueueFamilies(physicalDevice_);
    asyncCompute_ = std::make_unique<AsyncComputeContext>(physicalDevice_, device_, queueFamilies.graphics, queueFamilies.compute);
    createSwapchain();
    createImageViews();
    createRenderPass();
    materialDescriptorPool_ = std::make_unique<MaterialDescriptorPool>(device_);
    materialDescriptorPool_->initialize(256);
    materialPipelineCache_ = std::make_unique<MaterialPipelineCache>(device_, renderPass_, materialDescriptorPool_->layout(), ENGINE_SHADER_DIR, ENGINE_SOURCE_DIR);
    createFramebuffers();
    createCommandPool();
    gpuSimulation_ = std::make_unique<GpuSimulation>(physicalDevice_, device_, commandPool_, graphicsQueue_, ENGINE_SHADER_DIR);
    gpuSimulation_->initialize(100'000, 64);
    gpuSimulation_->createRayMarchingPipeline(renderPass_);
    pyroCoupling_ = std::make_unique<GpuPyroCoupling>(device_, ENGINE_SHADER_DIR);
    pyroCoupling_->initialize(gpuSimulation_->particleBuffer(), gpuSimulation_->densityView(), gpuSimulation_->temperatureView(), gpuSimulation_->velocityView(), gpuSimulation_->volumeSampler());
    particleCulling_ = std::make_unique<GpuParticleCulling>(physicalDevice_, device_, ENGINE_SHADER_DIR);
    radixSort_ = std::make_unique<GpuRadixSort>(device_, ENGINE_SHADER_DIR);
    hierarchicalScan_ = std::make_unique<HierarchicalPrefixScan>(device_, ENGINE_SHADER_DIR);
    createCommandBuffers();
    createSyncObjects();
}

VulkanRenderer::~VulkanRenderer() {
    if (device_ != VK_NULL_HANDLE) vkDeviceWaitIdle(device_);
    pyroCoupling_.reset();
    particleCulling_.reset();
    radixSort_.reset();
    hierarchicalScan_.reset();
    gpuSimulation_.reset();
    materialPipelineCache_.reset();
    materialDescriptorPool_.reset();
    asyncCompute_.reset();
    cleanupSwapchain();
    for (std::size_t i = 0; i < imageAvailableSemaphores_.size(); ++i) {
        vkDestroySemaphore(device_, imageAvailableSemaphores_[i], nullptr);
        vkDestroySemaphore(device_, renderFinishedSemaphores_[i], nullptr);
        vkDestroyFence(device_, inFlightFences_[i], nullptr);
    }
    if (commandPool_ != VK_NULL_HANDLE) vkDestroyCommandPool(device_, commandPool_, nullptr);
    if (device_ != VK_NULL_HANDLE) vkDestroyDevice(device_, nullptr);
    if (surface_ != VK_NULL_HANDLE) vkDestroySurfaceKHR(instance_, surface_, nullptr);
    if (instance_ != VK_NULL_HANDLE) vkDestroyInstance(instance_, nullptr);
}

void VulkanRenderer::createInstance() {
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "Vulkan Engine Sandbox";
    app.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    app.pEngineName = "Vulkan Engine";
    app.engineVersion = VK_MAKE_VERSION(0, 1, 0);
    app.apiVersion = VK_API_VERSION_1_2;

    std::uint32_t extensionCount = 0;
    const char** extensions = glfwGetRequiredInstanceExtensions(&extensionCount);
    if (!extensions) throw std::runtime_error("GLFW Vulkan extensions unavailable");
    VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    info.pApplicationInfo = &app;
    info.enabledExtensionCount = extensionCount;
    info.ppEnabledExtensionNames = extensions;
    if (vkCreateInstance(&info, nullptr, &instance_) != VK_SUCCESS)
        throw std::runtime_error("Failed to create Vulkan instance");
}

void VulkanRenderer::createSurface() {
    if (glfwCreateWindowSurface(instance_, window_, nullptr, &surface_) != VK_SUCCESS)
        throw std::runtime_error("Failed to create window surface");
}

uint32_t VulkanRenderer::GetQueueFamily() const {
    return findQueueFamilies(physicalDevice_).graphics;
}

VkCommandBuffer VulkanRenderer::GetCurrentCommandBuffer() const {
    return !frameActive_ || commandBuffers_.empty() ? VK_NULL_HANDLE : commandBuffers_[imageIndex_];
}

VulkanRenderer::QueueFamilies VulkanRenderer::findQueueFamilies(VkPhysicalDevice device) const {
    QueueFamilies result;
    std::uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, families.data());
    for (std::uint32_t i = 0; i < count; ++i) {
        if (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) result.graphics = i;
        if ((families[i].queueFlags & VK_QUEUE_COMPUTE_BIT) && !(families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && result.compute == UINT32_MAX) result.compute = i;
        VkBool32 present = VK_FALSE;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface_, &present);
        if (present) result.present = i;
        if (result.complete()) break;
    }
    if (result.compute == UINT32_MAX && result.graphics != UINT32_MAX) result.compute = result.graphics;
    return result;
}

void VulkanRenderer::pickPhysicalDevice() {
    std::uint32_t count = 0;
    vkEnumeratePhysicalDevices(instance_, &count, nullptr);
    if (!count) throw std::runtime_error("No Vulkan GPU found");
    std::vector<VkPhysicalDevice> devices(count);
    vkEnumeratePhysicalDevices(instance_, &count, devices.data());
    for (auto device : devices) {
        std::uint32_t extensionCount = 0;
        vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);
        std::vector<VkExtensionProperties> extensions(extensionCount);
        vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, extensions.data());
        bool hasSwapchain = false;
        for (const auto& extension : extensions)
            if (std::string(extension.extensionName) == VK_KHR_SWAPCHAIN_EXTENSION_NAME) hasSwapchain = true;
        if (hasSwapchain && findQueueFamilies(device).complete()) {
            physicalDevice_ = device;
            return;
        }
    }
    throw std::runtime_error("No suitable presentation GPU found");
}

void VulkanRenderer::createDevice() {
    const auto families = findQueueFamilies(physicalDevice_);
    std::set<std::uint32_t> uniqueFamilies{families.graphics, families.present, families.compute};
    constexpr float priority = 1.0f;
    std::vector<VkDeviceQueueCreateInfo> queues;
    for (auto family : uniqueFamilies) {
        VkDeviceQueueCreateInfo queue{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        queue.queueFamilyIndex = family;
        queue.queueCount = 1;
        queue.pQueuePriorities = &priority;
        queues.push_back(queue);
    }
    VkPhysicalDeviceFeatures features{};
    VkDeviceCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    info.queueCreateInfoCount = static_cast<std::uint32_t>(queues.size());
    info.pQueueCreateInfos = queues.data();
    info.enabledExtensionCount = 1;
    info.ppEnabledExtensionNames = deviceExtensions;
    info.pEnabledFeatures = &features;
    if (vkCreateDevice(physicalDevice_, &info, nullptr, &device_) != VK_SUCCESS)
        throw std::runtime_error("Failed to create logical device");
    vkGetDeviceQueue(device_, families.graphics, 0, &graphicsQueue_);
    vkGetDeviceQueue(device_, families.present, 0, &presentQueue_);
}

VkSurfaceFormatKHR VulkanRenderer::chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats) const {
    for (const auto& format : formats)
        if (format.format == VK_FORMAT_B8G8R8A8_SRGB && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) return format;
    return formats.front();
}

VkPresentModeKHR VulkanRenderer::choosePresentMode(const std::vector<VkPresentModeKHR>& modes) const {
    for (auto mode : modes) if (mode == VK_PRESENT_MODE_MAILBOX_KHR) return mode;
    return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D VulkanRenderer::chooseExtent(const VkSurfaceCapabilitiesKHR& capabilities) const {
    if (capabilities.currentExtent.width != std::numeric_limits<std::uint32_t>::max()) return capabilities.currentExtent;
    int width = 0, height = 0;
    glfwGetFramebufferSize(window_, &width, &height);
    VkExtent2D extent{static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height)};
    extent.width = std::clamp(extent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
    extent.height = std::clamp(extent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
    return extent;
}

void VulkanRenderer::createSwapchain() {
    VkSurfaceCapabilitiesKHR capabilities{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice_, surface_, &capabilities);
    std::uint32_t formatCount = 0, modeCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice_, surface_, &formatCount, nullptr);
    vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice_, surface_, &modeCount, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    std::vector<VkPresentModeKHR> modes(modeCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice_, surface_, &formatCount, formats.data());
    vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice_, surface_, &modeCount, modes.data());
    const auto format = chooseSurfaceFormat(formats);
    swapchainFormat_ = format.format;
    swapchainExtent_ = chooseExtent(capabilities);
    std::uint32_t imageCount = capabilities.minImageCount + 1;
    if (capabilities.maxImageCount > 0) imageCount = std::min(imageCount, capabilities.maxImageCount);
    const auto families = findQueueFamilies(physicalDevice_);
    VkSwapchainCreateInfoKHR info{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    info.surface = surface_;
    info.minImageCount = imageCount;
    info.imageFormat = swapchainFormat_;
    info.imageColorSpace = format.colorSpace;
    info.imageExtent = swapchainExtent_;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    const std::uint32_t indices[] = {families.graphics, families.present};
    if (families.graphics != families.present) {
        info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        info.queueFamilyIndexCount = 2;
        info.pQueueFamilyIndices = indices;
    } else info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.preTransform = capabilities.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = choosePresentMode(modes);
    info.clipped = VK_TRUE;
    if (vkCreateSwapchainKHR(device_, &info, nullptr, &swapchain_) != VK_SUCCESS)
        throw std::runtime_error("Failed to create swapchain");
    vkGetSwapchainImagesKHR(device_, swapchain_, &imageCount, nullptr);
    swapchainImages_.resize(imageCount);
    vkGetSwapchainImagesKHR(device_, swapchain_, &imageCount, swapchainImages_.data());
}

void VulkanRenderer::createImageViews() {
    swapchainImageViews_.resize(swapchainImages_.size());
    for (std::size_t i = 0; i < swapchainImages_.size(); ++i) {
        VkImageViewCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        info.image = swapchainImages_[i];
        info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        info.format = swapchainFormat_;
        info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        info.subresourceRange.baseMipLevel = 0;
        info.subresourceRange.levelCount = 1;
        info.subresourceRange.baseArrayLayer = 0;
        info.subresourceRange.layerCount = 1;
        if (vkCreateImageView(device_, &info, nullptr, &swapchainImageViews_[i]) != VK_SUCCESS)
            throw std::runtime_error("Failed to create swapchain image view");
    }
}

void VulkanRenderer::createRenderPass() {
    VkAttachmentDescription color{};
    color.format = swapchainFormat_;
    color.samples = VK_SAMPLE_COUNT_1_BIT;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    VkAttachmentReference reference{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &reference;
    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    info.attachmentCount = 1;
    info.pAttachments = &color;
    info.subpassCount = 1;
    info.pSubpasses = &subpass;
    info.dependencyCount = 1;
    info.pDependencies = &dependency;
    if (vkCreateRenderPass(device_, &info, nullptr, &renderPass_) != VK_SUCCESS)
        throw std::runtime_error("Failed to create render pass");
}

void VulkanRenderer::createFramebuffers() {
    framebuffers_.resize(swapchainImageViews_.size());
    for (std::size_t i = 0; i < swapchainImageViews_.size(); ++i) {
        VkImageView attachments[] = {swapchainImageViews_[i]};
        VkFramebufferCreateInfo info{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        info.renderPass = renderPass_;
        info.attachmentCount = 1;
        info.pAttachments = attachments;
        info.width = swapchainExtent_.width;
        info.height = swapchainExtent_.height;
        info.layers = 1;
        if (vkCreateFramebuffer(device_, &info, nullptr, &framebuffers_[i]) != VK_SUCCESS)
            throw std::runtime_error("Failed to create framebuffer");
    }
}

void VulkanRenderer::createCommandPool() {
    const auto families = findQueueFamilies(physicalDevice_);
    VkCommandPoolCreateInfo info{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    info.queueFamilyIndex = families.graphics;
    if (vkCreateCommandPool(device_, &info, nullptr, &commandPool_) != VK_SUCCESS)
        throw std::runtime_error("Failed to create command pool");
}

void VulkanRenderer::createCommandBuffers() {
    commandBuffers_.resize(framebuffers_.size());
    VkCommandBufferAllocateInfo info{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    info.commandPool = commandPool_;
    info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    info.commandBufferCount = static_cast<std::uint32_t>(commandBuffers_.size());
    if (vkAllocateCommandBuffers(device_, &info, commandBuffers_.data()) != VK_SUCCESS)
        throw std::runtime_error("Failed to allocate command buffers");
}

void VulkanRenderer::createSyncObjects() {
    imageAvailableSemaphores_.resize(maxFramesInFlight_);
    renderFinishedSemaphores_.resize(maxFramesInFlight_);
    inFlightFences_.resize(maxFramesInFlight_);
    imagesInFlight_.assign(swapchainImages_.size(), VK_NULL_HANDLE);
    VkSemaphoreCreateInfo semaphore{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    for (std::uint32_t i = 0; i < maxFramesInFlight_; ++i) {
        if (vkCreateSemaphore(device_, &semaphore, nullptr, &imageAvailableSemaphores_[i]) != VK_SUCCESS ||
            vkCreateSemaphore(device_, &semaphore, nullptr, &renderFinishedSemaphores_[i]) != VK_SUCCESS ||
            vkCreateFence(device_, &fence, nullptr, &inFlightFences_[i]) != VK_SUCCESS)
            throw std::runtime_error("Failed to create synchronization objects");
    }
}

void VulkanRenderer::cleanupSwapchain() {
    for (auto framebuffer : framebuffers_) vkDestroyFramebuffer(device_, framebuffer, nullptr);
    if (renderPass_ != VK_NULL_HANDLE) vkDestroyRenderPass(device_, renderPass_, nullptr);
    for (auto view : swapchainImageViews_) vkDestroyImageView(device_, view, nullptr);
    if (swapchain_ != VK_NULL_HANDLE) vkDestroySwapchainKHR(device_, swapchain_, nullptr);
    framebuffers_.clear(); swapchainImageViews_.clear(); swapchainImages_.clear();
}

void VulkanRenderer::recreateSwapchain() {
    int width = 0, height = 0;
    glfwGetFramebufferSize(window_, &width, &height);
    while (width == 0 || height == 0) {
        if (glfwWindowShouldClose(window_)) return;
        glfwGetFramebufferSize(window_, &width, &height);
        glfwWaitEvents();
    }
    vkDeviceWaitIdle(device_);
    cleanupSwapchain();
    createSwapchain(); createImageViews(); createRenderPass(); createFramebuffers(); createCommandBuffers();
    imagesInFlight_.assign(swapchainImages_.size(), VK_NULL_HANDLE);
}

void VulkanRenderer::beginFrame() {
    if (frameActive_) return;
    vkWaitForFences(device_, 1, &inFlightFences_[currentFrame_], VK_TRUE, UINT64_MAX);
    if (materialPipelineCache_) materialPipelineCache_->pollHotReload();
    VkResult result = vkAcquireNextImageKHR(device_, swapchain_, UINT64_MAX,
                                            imageAvailableSemaphores_[currentFrame_], VK_NULL_HANDLE, &imageIndex_);
    if (result == VK_ERROR_OUT_OF_DATE_KHR) { recreateSwapchain(); return; }
    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) throw std::runtime_error("Failed to acquire swapchain image");
    if (imagesInFlight_[imageIndex_] != VK_NULL_HANDLE) vkWaitForFences(device_, 1, &imagesInFlight_[imageIndex_], VK_TRUE, UINT64_MAX);
    imagesInFlight_[imageIndex_] = inFlightFences_[currentFrame_];
    vkResetFences(device_, 1, &inFlightFences_[currentFrame_]);
    vkResetCommandBuffer(commandBuffers_[imageIndex_], 0);
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    if (vkBeginCommandBuffer(commandBuffers_[imageIndex_], &begin) != VK_SUCCESS) throw std::runtime_error("Failed to begin command buffer");
    VkClearValue clear{{0.015f, 0.02f, 0.035f, 1.0f}};
    VkRenderPassBeginInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    pass.renderPass = renderPass_; pass.framebuffer = framebuffers_[imageIndex_]; pass.renderArea.extent = swapchainExtent_;
    pass.clearValueCount = 1; pass.pClearValues = &clear;
    gpuSimulation_->preparePyroForCompute(commandBuffers_[imageIndex_]);
    gpuSimulation_->recordCompute(commandBuffers_[imageIndex_], 1.0f / 60.0f, 100'000);
    if (pyroCoupling_) {
        pyroCoupling_->record(commandBuffers_[imageIndex_], 100'000, 64);
        VkMemoryBarrier couplingBarrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
        couplingBarrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        couplingBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
        vkCmdPipelineBarrier(commandBuffers_[imageIndex_], VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 1, &couplingBarrier, 0, nullptr, 0, nullptr);
    }
    gpuSimulation_->recordPyro(commandBuffers_[imageIndex_], 1.0f / 60.0f);
    gpuSimulation_->preparePyroForGraphics(commandBuffers_[imageIndex_]);
    if (particleCulling_ && particleBuffer_ != VK_NULL_HANDLE && visibleParticleIdsBuffer_ != VK_NULL_HANDLE && visibleParticleCountBuffer_ != VK_NULL_HANDLE && hizDepthView_ != VK_NULL_HANDLE) {
        struct CullConstants { float viewProjection[16]; float cameraPosition[3]; float radius; std::uint32_t particleCount; std::uint32_t width; std::uint32_t height; float depthBias; } constants{};
        constants.particleCount = 100'000; constants.width = swapchainExtent_.width; constants.height = swapchainExtent_.height; constants.radius = 0.01f; constants.depthBias = 0.002f;
        particleCulling_->record(commandBuffers_[imageIndex_], constants.particleCount, &constants);
        VkBufferMemoryBarrier cullToSort{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
        cullToSort.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; cullToSort.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
        cullToSort.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; cullToSort.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        cullToSort.buffer = visibleParticleIdsBuffer_; cullToSort.offset = 0; cullToSort.size = VK_WHOLE_SIZE;
        vkCmdPipelineBarrier(commandBuffers_[imageIndex_], VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr, 1, &cullToSort, 0, nullptr);
        radixSort_->record(commandBuffers_[imageIndex_], constants.particleCount, 32);
        VkBufferMemoryBarrier sortToScan{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
        sortToScan.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; sortToScan.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
        sortToScan.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; sortToScan.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        sortToScan.buffer = visibleParticleIdsBuffer_; sortToScan.offset = 0; sortToScan.size = VK_WHOLE_SIZE;
        vkCmdPipelineBarrier(commandBuffers_[imageIndex_], VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr, 1, &sortToScan, 0, nullptr);
        hierarchicalScan_->record(commandBuffers_[imageIndex_], 2'097'152);
    }
    beginSwapchainRenderPass();
    frameActive_ = true;
}

void VulkanRenderer::beginSwapchainRenderPass() {
    if (renderPassActive_) return;
    VkClearValue clear{{0.015f, 0.02f, 0.035f, 1.0f}};
    VkRenderPassBeginInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    pass.renderPass = renderPass_;
    pass.framebuffer = framebuffers_[imageIndex_];
    pass.renderArea.extent = swapchainExtent_;
    pass.clearValueCount = 1;
    pass.pClearValues = &clear;
    vkCmdBeginRenderPass(commandBuffers_[imageIndex_], &pass, VK_SUBPASS_CONTENTS_INLINE);
    renderPassActive_ = true;
}

void VulkanRenderer::endSwapchainRenderPass() {
    if (!renderPassActive_) return;
    vkCmdEndRenderPass(commandBuffers_[imageIndex_]);
    renderPassActive_ = false;
}

void VulkanRenderer::drawParticles() {
    // Particle draw consumes the culled/sorted ID stream when graphics resources are initialized.
}
void VulkanRenderer::drawPyroVolume() {
    if (gpuSimulation_) gpuSimulation_->recordRayMarching(commandBuffers_[imageIndex_], swapchainExtent_);
}

void VulkanRenderer::endFrame() {
    if (!frameActive_) return;
    if (renderPassActive_) {
        // Record ImGui draw data into the active command buffer before ending the render pass
        LAEEB::ImGuiLayer::End(commandBuffers_[imageIndex_]);
        vkCmdEndRenderPass(commandBuffers_[imageIndex_]);
        renderPassActive_ = false;
    }
    if (vkEndCommandBuffer(commandBuffers_[imageIndex_]) != VK_SUCCESS) throw std::runtime_error("Failed to record command buffer");
    VkSemaphore waitSemaphores[] = {imageAvailableSemaphores_[currentFrame_]};
    VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
    VkSemaphore signalSemaphores[] = {renderFinishedSemaphores_[currentFrame_]};
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.waitSemaphoreCount = 1; submit.pWaitSemaphores = waitSemaphores; submit.pWaitDstStageMask = waitStages;
    submit.commandBufferCount = 1; submit.pCommandBuffers = &commandBuffers_[imageIndex_];
    submit.signalSemaphoreCount = 1; submit.pSignalSemaphores = signalSemaphores;
    if (vkQueueSubmit(graphicsQueue_, 1, &submit, inFlightFences_[currentFrame_]) != VK_SUCCESS) throw std::runtime_error("Failed to submit draw command buffer");
    VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    present.waitSemaphoreCount = 1; present.pWaitSemaphores = signalSemaphores;
    present.swapchainCount = 1; present.pSwapchains = &swapchain_; present.pImageIndices = &imageIndex_;
    const VkResult result = vkQueuePresentKHR(presentQueue_, &present);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) recreateSwapchain();
    else if (result != VK_SUCCESS) throw std::runtime_error("Failed to present swapchain image");
    currentFrame_ = (currentFrame_ + 1) % maxFramesInFlight_;
    frameActive_ = false;
}

void VulkanRenderer::resize() { recreateSwapchain(); }

} // namespace engine::renderer
