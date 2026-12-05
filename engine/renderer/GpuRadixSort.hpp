#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>
#include <string>
namespace engine::renderer {
class GpuRadixSort {
public:
    GpuRadixSort(VkDevice device,std::string shaderDirectory);
    ~GpuRadixSort();
    void initialize(VkBuffer inputKeys,VkBuffer inputValues,VkBuffer scratchKeys,VkBuffer scratchValues,VkBuffer histogram,VkBuffer binOffsets,VkBuffer binHeads,std::uint32_t maxElements);
    void record(VkCommandBuffer commandBuffer,std::uint32_t count,std::uint32_t keyBits=32);
private:
    VkDevice device_; std::string shaderDirectory_; std::uint32_t maxElements_=0;
    VkBuffer inputKeys_=VK_NULL_HANDLE,inputValues_=VK_NULL_HANDLE,scratchKeys_=VK_NULL_HANDLE,scratchValues_=VK_NULL_HANDLE,histogram_=VK_NULL_HANDLE,binOffsets_=VK_NULL_HANDLE,binHeads_=VK_NULL_HANDLE;
    VkDescriptorSetLayout histogramLayout_=VK_NULL_HANDLE,scatterLayout_=VK_NULL_HANDLE; VkDescriptorPool descriptorPool_=VK_NULL_HANDLE; VkDescriptorSet histogramSet_=VK_NULL_HANDLE,scatterSet_=VK_NULL_HANDLE; VkPipelineLayout histogramPipelineLayout_=VK_NULL_HANDLE,scatterPipelineLayout_=VK_NULL_HANDLE; VkPipeline histogramPipeline_=VK_NULL_HANDLE,scatterPipeline_=VK_NULL_HANDLE;
};
}
