#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <string>
#include <vector>

namespace engine::renderer {

struct GpuCollider {
    float data0[4]{};
    float data1[4]{};
    float data2[4]{};
};

class GpuCollisionSolver {
public:
    GpuCollisionSolver(VkPhysicalDevice physicalDevice, VkDevice device, std::string shaderDirectory);
    ~GpuCollisionSolver();

    GpuCollisionSolver(const GpuCollisionSolver&) = delete;
    GpuCollisionSolver& operator=(const GpuCollisionSolver&) = delete;

    void initialize(VkBuffer particleBuffer, std::uint32_t maxColliders);
    void setColliders(const std::vector<GpuCollider>& colliders);
    void record(VkCommandBuffer commandBuffer, VkBuffer particleBuffer,
                std::uint32_t particleCount, float dt, float particleRadius);

private:
    struct Buffer { VkBuffer buffer = VK_NULL_HANDLE; VkDeviceMemory memory = VK_NULL_HANDLE; };
    std::vector<char> readShader() const;
    VkShaderModule createShaderModule(const std::vector<char>& code) const;
    std::uint32_t findMemoryType(std::uint32_t filter, VkMemoryPropertyFlags properties) const;
    Buffer createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties) const;

    VkPhysicalDevice physicalDevice_;
    VkDevice device_;
    std::string shaderDirectory_;
    Buffer colliderBuffer_;
    VkDescriptorSetLayout layout_ = VK_NULL_HANDLE;
    VkDescriptorPool descriptorPool_ = VK_NULL_HANDLE;
    VkDescriptorSet descriptorSet_ = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout_ = VK_NULL_HANDLE;
    VkPipeline pipeline_ = VK_NULL_HANDLE;
    std::uint32_t colliderCount_ = 0;
};

} // namespace engine::renderer
