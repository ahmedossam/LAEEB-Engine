#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <optional>

namespace engine::renderer {

class AsyncComputeContext {
public:
    AsyncComputeContext(VkPhysicalDevice physicalDevice, VkDevice device,
                        std::uint32_t graphicsFamily, std::uint32_t preferredComputeFamily);
    ~AsyncComputeContext();

    AsyncComputeContext(const AsyncComputeContext&) = delete;
    AsyncComputeContext& operator=(const AsyncComputeContext&) = delete;

    [[nodiscard]] bool available() const { return computeQueue_ != VK_NULL_HANDLE; }
    [[nodiscard]] std::uint32_t computeFamily() const { return computeFamily_; }
    [[nodiscard]] VkQueue queue() const { return computeQueue_; }
    [[nodiscard]] VkCommandPool commandPool() const { return commandPool_; }
    [[nodiscard]] VkSemaphore timeline() const { return timelineSemaphore_; }

    void begin(VkCommandBuffer commandBuffer);
    std::uint64_t submit(VkCommandBuffer commandBuffer, VkPipelineStageFlags waitStage,
                         VkSemaphore waitSemaphore = VK_NULL_HANDLE);
    void wait(std::uint64_t value) const;

    static void recordImageOwnershipRelease(VkCommandBuffer commandBuffer, VkImage image,
                                             VkImageLayout layout, std::uint32_t graphicsFamily,
                                             std::uint32_t computeFamily);
    static void recordImageOwnershipAcquire(VkCommandBuffer commandBuffer, VkImage image,
                                             VkImageLayout layout, std::uint32_t graphicsFamily,
                                             std::uint32_t computeFamily);

private:
    std::optional<std::uint32_t> findDedicatedComputeFamily(std::uint32_t preferred) const;
    void createCommandPool();
    void createTimelineSemaphore();

    VkPhysicalDevice physicalDevice_;
    VkDevice device_;
    std::uint32_t graphicsFamily_;
    std::uint32_t computeFamily_ = VK_QUEUE_FAMILY_IGNORED;
    VkQueue computeQueue_ = VK_NULL_HANDLE;
    VkCommandPool commandPool_ = VK_NULL_HANDLE;
    VkSemaphore timelineSemaphore_ = VK_NULL_HANDLE;
    std::uint64_t nextSignalValue_ = 0;
};

} // namespace engine::renderer
