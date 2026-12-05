#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>
#include <string>
#include <vector>
namespace engine::renderer {
class GpuUniformGrid {
public:
    GpuUniformGrid(VkPhysicalDevice physicalDevice,VkDevice device,std::string shaderDirectory);
    ~GpuUniformGrid();
    void initialize(VkBuffer particleBuffer,std::uint32_t maxParticles,std::uint32_t maxCells);
    void recordBuild(VkCommandBuffer commandBuffer,std::uint32_t particleCount,float cellSize,
                     const float origin[3],const std::uint32_t dimensions[3]);
    void recordScatter(VkCommandBuffer commandBuffer,std::uint32_t particleCount);
    [[nodiscard]] VkBuffer sortedParticleIds() const { return sortedParticleIds_.buffer; }
    [[nodiscard]] VkBuffer cellOffsets() const { return cellOffsets_.buffer; }
    [[nodiscard]] VkBuffer cellHeads() const { return cellHeads_.buffer; }
    [[nodiscard]] VkBuffer cellCounts() const { return cellCounts_.buffer; }
private:
    struct Buffer { VkBuffer buffer=VK_NULL_HANDLE; VkDeviceMemory memory=VK_NULL_HANDLE; };
    std::vector<char> readShader(const char* name) const;
    VkShaderModule shader(const std::vector<char>& code) const;
    Buffer createBuffer(VkDeviceSize size,VkBufferUsageFlags usage,VkMemoryPropertyFlags properties) const;
    std::uint32_t memoryType(std::uint32_t bits,VkMemoryPropertyFlags flags) const;
    void destroy(Buffer& b);
    VkPhysicalDevice physicalDevice_; VkDevice device_; std::string shaderDirectory_;
    Buffer particleCells_,cellCounts_,cellOffsets_,cellHeads_,sortedParticleIds_;
    VkDescriptorSetLayout buildLayout_=VK_NULL_HANDLE,scatterLayout_=VK_NULL_HANDLE;
    VkDescriptorPool pool_=VK_NULL_HANDLE; VkDescriptorSet buildSet_=VK_NULL_HANDLE,scatterSet_=VK_NULL_HANDLE;
    VkPipelineLayout buildPipelineLayout_=VK_NULL_HANDLE,scatterPipelineLayout_=VK_NULL_HANDLE;
    VkPipeline buildPipeline_=VK_NULL_HANDLE,scatterPipeline_=VK_NULL_HANDLE;
    std::uint32_t maxCells_=0;
};
}
