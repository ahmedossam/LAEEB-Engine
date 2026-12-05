#include "AsyncCompute.hpp"

#include <array>
#include <stdexcept>
#include <vector>

namespace engine::renderer {

AsyncComputeContext::AsyncComputeContext(VkPhysicalDevice physicalDevice, VkDevice device,
                                         std::uint32_t graphicsFamily,
                                         std::uint32_t preferredComputeFamily)
    : physicalDevice_(physicalDevice), device_(device), graphicsFamily_(graphicsFamily) {
    const auto family = findDedicatedComputeFamily(preferredComputeFamily);
    if (!family.has_value()) return;
    computeFamily_ = *family;
    vkGetDeviceQueue(device_, computeFamily_, 0, &computeQueue_);
    createCommandPool();
    createTimelineSemaphore();
}

AsyncComputeContext::~AsyncComputeContext() {
    if (device_ == VK_NULL_HANDLE) return;
    vkDeviceWaitIdle(device_);
    if (timelineSemaphore_ != VK_NULL_HANDLE) vkDestroySemaphore(device_, timelineSemaphore_, nullptr);
    if (commandPool_ != VK_NULL_HANDLE) vkDestroyCommandPool(device_, commandPool_, nullptr);
}

std::optional<std::uint32_t> AsyncComputeContext::findDedicatedComputeFamily(std::uint32_t preferred) const {
    std::uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice_, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice_, &count, families.data());
    auto isDedicated = [](const VkQueueFamilyProperties& family) {
        return (family.queueFlags & VK_QUEUE_COMPUTE_BIT) && !(family.queueFlags & VK_QUEUE_GRAPHICS_BIT);
    };
    if (preferred < count && isDedicated(families[preferred])) return preferred;
    for (std::uint32_t i = 0; i < count; ++i) if (isDedicated(families[i])) return i;
    return std::nullopt;
}

void AsyncComputeContext::createCommandPool() {
    VkCommandPoolCreateInfo info{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    info.queueFamilyIndex = computeFamily_;
    if (vkCreateCommandPool(device_, &info, nullptr, &commandPool_) != VK_SUCCESS)
        throw std::runtime_error("Failed to create async compute command pool");
}

void AsyncComputeContext::createTimelineSemaphore() {
    VkSemaphoreTypeCreateInfo type{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
    type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
    type.initialValue = 0;
    VkSemaphoreCreateInfo info{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    info.pNext = &type;
    if (vkCreateSemaphore(device_, &info, nullptr, &timelineSemaphore_) != VK_SUCCESS)
        throw std::runtime_error("Failed to create async timeline semaphore");
}

void AsyncComputeContext::begin(VkCommandBuffer commandBuffer) {
    VkCommandBufferBeginInfo info{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (vkBeginCommandBuffer(commandBuffer, &info) != VK_SUCCESS)
        throw std::runtime_error("Failed to begin async compute command buffer");
}

std::uint64_t AsyncComputeContext::submit(VkCommandBuffer commandBuffer, VkPipelineStageFlags waitStage,
                                          VkSemaphore waitSemaphore) {
    if (!available()) return 0;
    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS)
        throw std::runtime_error("Failed to end async compute command buffer");
    const auto signalValue = ++nextSignalValue_;
    VkTimelineSemaphoreSubmitInfo timeline{VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO};
    timeline.signalSemaphoreValueCount = 1;
    timeline.pSignalSemaphoreValues = &signalValue;
    std::array<VkSemaphore, 1> signals{timelineSemaphore_};
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.pNext = &timeline;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &commandBuffer;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = signals.data();
    VkPipelineStageFlags stage = waitStage;
    if (waitSemaphore != VK_NULL_HANDLE) {
        submit.waitSemaphoreCount = 1;
        submit.pWaitSemaphores = &waitSemaphore;
        submit.pWaitDstStageMask = &stage;
    }
    if (vkQueueSubmit(computeQueue_, 1, &submit, VK_NULL_HANDLE) != VK_SUCCESS)
        throw std::runtime_error("Failed to submit async compute work");
    return signalValue;
}

void AsyncComputeContext::wait(std::uint64_t value) const {
    if (!available() || value == 0) return;
    VkSemaphoreWaitInfo info{VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO};
    info.semaphoreCount = 1; info.pSemaphores = &timelineSemaphore_; info.pValues = &value;
    if (vkWaitSemaphores(device_, &info, UINT64_MAX) != VK_SUCCESS)
        throw std::runtime_error("Failed waiting for async compute timeline");
}

void AsyncComputeContext::recordImageOwnershipRelease(VkCommandBuffer commandBuffer, VkImage image,
                                                       VkImageLayout layout, std::uint32_t graphicsFamily,
                                                       std::uint32_t computeFamily) {
    VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
    barrier.dstAccessMask = 0;
    barrier.oldLayout = layout; barrier.newLayout = layout;
    barrier.srcQueueFamilyIndex = graphicsFamily; barrier.dstQueueFamilyIndex = computeFamily;
    barrier.image = image; barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = 1; barrier.subresourceRange.layerCount = 1;
    vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                         0, 0, nullptr, 0, nullptr, 1, &barrier);
}

void AsyncComputeContext::recordImageOwnershipAcquire(VkCommandBuffer commandBuffer, VkImage image,
                                                       VkImageLayout layout, std::uint32_t graphicsFamily,
                                                       std::uint32_t computeFamily) {
    VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    barrier.oldLayout = layout; barrier.newLayout = layout;
    barrier.srcQueueFamilyIndex = computeFamily; barrier.dstQueueFamilyIndex = graphicsFamily;
    barrier.image = image; barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = 1; barrier.subresourceRange.layerCount = 1;
    vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                         0, 0, nullptr, 0, nullptr, 1, &barrier);
}

} // namespace engine::renderer
