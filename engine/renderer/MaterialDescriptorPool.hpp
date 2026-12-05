#pragma once

#include "ShaderHotReload.hpp"
#include <vulkan/vulkan.h>
#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>

namespace engine::renderer {

enum MaterialFlags : std::uint32_t {
    HasBaseColor = 1u, HasNormal = 2u, HasMetalRough = 4u,
    HasAO = 8u, HasEmissive = 16u, AlphaMask = 32u
};

struct MaterialGpu {
    VkDescriptorSet descriptorSet{}; // set = 2: Substance Painter texture maps
    std::uint32_t flags{};
};

class MaterialDescriptorPool {
public:
    explicit MaterialDescriptorPool(VkDevice device);
    ~MaterialDescriptorPool();
    MaterialDescriptorPool(const MaterialDescriptorPool&) = delete;

    void initialize(std::uint32_t maxMaterials);
    MaterialGpu allocate(std::uint32_t flags, VkImageView base, VkImageView normal,
                         VkImageView metallicRoughness, VkImageView ao,
                         VkImageView emissive, VkSampler sampler);
    VkDescriptorSetLayout layout() const { return layout_; }

private:
    VkDevice device_{};
    VkDescriptorSetLayout layout_{};
    VkDescriptorPool pool_{};
};

class MaterialPipelineCache {
public:
    MaterialPipelineCache(VkDevice device, VkRenderPass pass,
                          VkDescriptorSetLayout textureLayout,
                          std::string shaderDirectory,
                          std::string sourceDirectory = {});
    ~MaterialPipelineCache();
    MaterialPipelineCache(const MaterialPipelineCache&) = delete;

    VkPipeline get(std::uint32_t flags);
    void pollHotReload();
    void bind(VkCommandBuffer commandBuffer, std::uint32_t flags,
              VkDescriptorSet cameraSet, VkDescriptorSet materialDataSet,
              const MaterialGpu& material) const;
    VkPipelineLayout layout() const { return pipelineLayout_; }
    VkDescriptorSetLayout materialDataLayout() const { return materialDataLayout_; }

private:
    VkShaderModule load(const std::string& path) const;
    VkPipeline create(std::uint32_t flags);
    void invalidatePipelines();

    VkDevice device_{};
    VkRenderPass renderPass_{};
    VkDescriptorSetLayout textureLayout_{};
    VkDescriptorSetLayout materialDataLayout_{};
    VkPipelineLayout pipelineLayout_{};
    std::string shaderDirectory_;
    std::unordered_map<std::uint32_t, VkPipeline> variants_;
    ShaderHotReload hotReload_;
};

} // namespace engine::renderer
