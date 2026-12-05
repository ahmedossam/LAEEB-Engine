#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>
#include <string>
namespace engine::renderer {
class GpuGridCollisionDetection {
public:
    GpuGridCollisionDetection(VkDevice device,std::string shaderDirectory); ~GpuGridCollisionDetection();
    void initialize(VkBuffer particles,VkBuffer cellOffsets,VkBuffer sortedIds,VkBuffer colliders,VkBuffer candidateCount,VkBuffer candidatePairs);
    void record(VkCommandBuffer commandBuffer,std::uint32_t particleCount,std::uint32_t colliderCount);
private:
    VkDevice device_; std::string shaderDirectory_; VkDescriptorSetLayout layout_=VK_NULL_HANDLE; VkDescriptorPool pool_=VK_NULL_HANDLE; VkDescriptorSet set_=VK_NULL_HANDLE; VkPipelineLayout pipelineLayout_=VK_NULL_HANDLE; VkPipeline pipeline_=VK_NULL_HANDLE;
};
}
