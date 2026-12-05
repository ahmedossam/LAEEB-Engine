#pragma once
#include <cstdint>
#include <string>
#include <vulkan/vulkan.h>
namespace engine::renderer {
class GpuPyroCoupling {
public:
    GpuPyroCoupling(VkDevice device,std::string shaderDirectory); ~GpuPyroCoupling();
    void initialize(VkBuffer particles,VkImageView density,VkImageView temperature,VkImageView velocity,VkSampler sampler);
    void record(VkCommandBuffer commandBuffer,std::uint32_t particleCount,std::uint32_t resolution);
private:
    VkDevice device_; std::string shaderDirectory_; VkDescriptorSetLayout layout_=VK_NULL_HANDLE; VkDescriptorPool pool_=VK_NULL_HANDLE; VkDescriptorSet set_=VK_NULL_HANDLE; VkPipelineLayout pipelineLayout_=VK_NULL_HANDLE; VkPipeline pipeline_=VK_NULL_HANDLE;
};
}
