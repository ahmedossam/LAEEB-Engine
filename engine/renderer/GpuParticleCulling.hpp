#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>
#include <string>
namespace engine::renderer {
class GpuParticleCulling {
public:
    GpuParticleCulling(VkPhysicalDevice physicalDevice,VkDevice device,std::string shaderDirectory);
    ~GpuParticleCulling();
    void initialize(VkBuffer particleBuffer,VkBuffer visibleIdsBuffer,VkBuffer visibleCountBuffer,VkImageView hizView,VkSampler hizSampler,std::uint32_t maxParticles);
    void record(VkCommandBuffer commandBuffer,std::uint32_t particleCount,const void* pushConstants);
private:
    VkPhysicalDevice physicalDevice_; VkDevice device_; std::string shaderDirectory_; std::uint32_t maxParticles_=0;
    VkDescriptorSetLayout layout_=VK_NULL_HANDLE; VkDescriptorPool pool_=VK_NULL_HANDLE; VkDescriptorSet set_=VK_NULL_HANDLE; VkPipelineLayout pipelineLayout_=VK_NULL_HANDLE; VkPipeline pipeline_=VK_NULL_HANDLE;
};
}
