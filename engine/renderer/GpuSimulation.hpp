#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <string>
#include <vector>

namespace engine::renderer {

struct GpuParticle {
    float position[4]{};
    float velocity[4]{};
    float life[4]{};
};

class GpuSimulation {
public:
    GpuSimulation(VkPhysicalDevice physicalDevice, VkDevice device, VkCommandPool commandPool,
                  VkQueue computeQueue, std::string shaderDirectory);
    ~GpuSimulation();

    GpuSimulation(const GpuSimulation&) = delete;
    GpuSimulation& operator=(const GpuSimulation&) = delete;

    void initialize(std::uint32_t maxParticles, std::uint32_t resolution);
    void recordCompute(VkCommandBuffer commandBuffer, float dt, std::uint32_t particleCount);
    void recordPyro(VkCommandBuffer commandBuffer, float dt);
    void createRayMarchingPipeline(VkRenderPass renderPass);
    void recordRayMarching(VkCommandBuffer commandBuffer, VkExtent2D extent);
    void preparePyroForCompute(VkCommandBuffer commandBuffer);
    void preparePyroForGraphics(VkCommandBuffer commandBuffer);

    [[nodiscard]] VkDescriptorSet particleDescriptorSet() const { return particleDescriptorSet_; }
    [[nodiscard]] VkDescriptorSet pyroDescriptorSet() const { return pyroDescriptorSet_; }
    [[nodiscard]] VkPipeline particlePipeline() const { return particlePipeline_; }
    [[nodiscard]] VkPipeline pyroPipeline() const { return pyroPipeline_; }
    [[nodiscard]] VkBuffer particleBuffer() const { return particleBuffer_.buffer; }
    [[nodiscard]] VkImageView densityView() const { return density_.view; }
    [[nodiscard]] VkImageView temperatureView() const { return temperature_.view; }
    [[nodiscard]] VkImageView fuelView() const { return fuel_.view; }
    [[nodiscard]] VkImageView velocityView() const { return velocity_.view; }
    [[nodiscard]] VkImageView occupancyView() const { return occupancy_.view; }
    [[nodiscard]] VkSampler volumeSampler() const { return volumeSampler_; }

private:
    struct Buffer { VkBuffer buffer = VK_NULL_HANDLE; VkDeviceMemory memory = VK_NULL_HANDLE; };
    struct Image3D { VkImage image = VK_NULL_HANDLE; VkDeviceMemory memory = VK_NULL_HANDLE; VkImageView view = VK_NULL_HANDLE; };

    std::vector<char> readShader(const std::string& name) const;
    VkShaderModule createShaderModule(const std::vector<char>& code) const;
    std::uint32_t findMemoryType(std::uint32_t filter, VkMemoryPropertyFlags properties) const;
    Buffer createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties) const;
    Image3D createImage3D(VkFormat format, std::uint32_t resolution, VkImageUsageFlags usage) const;
    void createParticleResources(std::uint32_t maxParticles);
    void createPyroResources(std::uint32_t resolution);
    void createDescriptorSets();
    void createParticlePipeline();
    void createPyroPipeline();
    void createRayDescriptorResources();
    void destroyBuffer(Buffer& buffer);
    void destroyImage(Image3D& image);

    VkPhysicalDevice physicalDevice_;
    VkDevice device_;
    VkCommandPool commandPool_;
    VkQueue computeQueue_;
    std::string shaderDirectory_;
    Buffer particleBuffer_;
    Image3D density_, temperature_, fuel_, velocity_, occupancy_;
    VkDescriptorSetLayout particleLayout_ = VK_NULL_HANDLE;
    VkDescriptorSetLayout pyroLayout_ = VK_NULL_HANDLE;
    VkPipelineLayout particlePipelineLayout_ = VK_NULL_HANDLE;
    VkPipelineLayout pyroPipelineLayout_ = VK_NULL_HANDLE;
    VkPipeline particlePipeline_ = VK_NULL_HANDLE;
    VkPipeline pyroPipeline_ = VK_NULL_HANDLE;
    VkDescriptorPool descriptorPool_ = VK_NULL_HANDLE;
    VkDescriptorSet particleDescriptorSet_ = VK_NULL_HANDLE;
    VkDescriptorSet pyroDescriptorSet_ = VK_NULL_HANDLE;
    VkDescriptorSetLayout rayLayout_ = VK_NULL_HANDLE;
    VkDescriptorSet rayDescriptorSet_ = VK_NULL_HANDLE;
    VkPipelineLayout rayPipelineLayout_ = VK_NULL_HANDLE;
    VkPipeline rayPipeline_ = VK_NULL_HANDLE;
    VkSampler volumeSampler_ = VK_NULL_HANDLE;
    std::uint32_t resolution_ = 0;
    bool pyroHasBeenPresented_ = false;
};

} // namespace engine::renderer
