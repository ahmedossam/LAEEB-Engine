#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>
#include <string>
#include <vector>
namespace engine::renderer {
class GpuPrefixScan {
public:
    GpuPrefixScan(VkDevice device,std::string shaderDirectory);
    ~GpuPrefixScan();
    void initialize(VkBuffer counts,VkBuffer offsets,std::uint32_t maxElements=1024);
    void record(VkCommandBuffer commandBuffer,std::uint32_t elementCount);
private:
    std::vector<char> readShader() const;
    VkShaderModule createShader(const std::vector<char>& code) const;
    VkDevice device_; std::string shaderDirectory_; VkDescriptorSetLayout layout_=VK_NULL_HANDLE; VkDescriptorPool pool_=VK_NULL_HANDLE; VkDescriptorSet set_=VK_NULL_HANDLE; VkPipelineLayout pipelineLayout_=VK_NULL_HANDLE; VkPipeline pipeline_=VK_NULL_HANDLE; std::uint32_t maxElements_=0;
};
}
