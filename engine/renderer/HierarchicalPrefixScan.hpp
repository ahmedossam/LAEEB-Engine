#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>
#include <string>
namespace engine::renderer {
class HierarchicalPrefixScan {
public:
    HierarchicalPrefixScan(VkDevice device,std::string shaderDirectory); ~HierarchicalPrefixScan();
    void initialize(VkBuffer input,VkBuffer output,VkBuffer blockSums,VkBuffer blockOffsets,std::uint32_t maxElements);
    void record(VkCommandBuffer commandBuffer,std::uint32_t elementCount);
private:
    VkDevice device_; std::string shaderDirectory_; std::uint32_t maxElements_=0;
    VkBuffer input_=VK_NULL_HANDLE,output_=VK_NULL_HANDLE,blockSums_=VK_NULL_HANDLE,blockOffsets_=VK_NULL_HANDLE;
    VkDescriptorSetLayout blockLayout_=VK_NULL_HANDLE,addLayout_=VK_NULL_HANDLE; VkDescriptorPool pool_=VK_NULL_HANDLE; VkDescriptorSet blockSet_=VK_NULL_HANDLE,addSet_=VK_NULL_HANDLE; VkPipelineLayout blockPipelineLayout_=VK_NULL_HANDLE,addPipelineLayout_=VK_NULL_HANDLE; VkPipeline blockPipeline_=VK_NULL_HANDLE,addPipeline_=VK_NULL_HANDLE;
};
}
