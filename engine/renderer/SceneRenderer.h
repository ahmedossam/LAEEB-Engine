#pragma once

#include <vulkan/vulkan.h>
#include <glm.hpp>
#include <vector>
#include <memory>
#include <unordered_map>
#include <string>

#include "engine/scene/PrimitiveMesh.h"

namespace LAEEB {

/// A single GPU-resident mesh: vertex buffer + index buffer.
struct GPUMesh {
    VkBuffer       VertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory VertexMemory = VK_NULL_HANDLE;
    VkBuffer       IndexBuffer  = VK_NULL_HANDLE;
    VkDeviceMemory IndexMemory  = VK_NULL_HANDLE;
    uint32_t       IndexCount   = 0;
};

/// Push constants sent to the vertex & fragment shaders every draw call.
struct MeshPushConstants {
    glm::mat4 ViewProj;
    glm::mat4 Model;
    glm::vec4 Color;
    float     DensityScale   = 1.0f;
    float     LightIntensity = 2.0f;
    float     Roughness      = 0.5f;
    float     Padding        = 0.0f;
};

/// Manages GPU mesh buffers and an interactive Slang/Vulkan pipeline.
/// Supports runtime hot-reloading with safe failure fallback.
class SceneRenderer {
public:
    SceneRenderer(VkPhysicalDevice physDevice, VkDevice device,
                  VkRenderPass renderPass, const std::string& shaderDir);
    ~SceneRenderer();

    SceneRenderer(const SceneRenderer&) = delete;
    SceneRenderer& operator=(const SceneRenderer&) = delete;

    /// Upload a MeshData to GPU and register it under a name.
    void RegisterMesh(const std::string& name, const MeshData& data);

    /// Live shader replacement with safe fallback on failure
    bool RecreatePipelineFromSpirV(const std::vector<uint32_t>& vertSpv,
                                  const std::vector<uint32_t>& fragSpv);

    /// Update live artistic workbench parameters
    void SetArtisticParameters(float densityScale, float lightIntensity, float roughness) {
        m_DensityScale   = densityScale;
        m_LightIntensity = lightIntensity;
        m_Roughness      = roughness;
    }

    float GetDensityScale()   const { return m_DensityScale; }
    float GetLightIntensity() const { return m_LightIntensity; }
    float GetRoughness()      const { return m_Roughness; }

    /// Draw a registered mesh with given transform color and view-proj matrix.
    void Draw(VkCommandBuffer cmd,
              const std::string& meshName,
              const glm::mat4& model,
              const glm::vec4& color,
              const glm::mat4& viewProj);

private:
    void CreatePipeline(VkRenderPass renderPass, const std::string& shaderDir);
    void DestroyMesh(GPUMesh& mesh);

    uint32_t FindMemoryType(uint32_t typeBits, VkMemoryPropertyFlags props) const;
    void     CreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
                          VkMemoryPropertyFlags props,
                          VkBuffer& outBuf, VkDeviceMemory& outMem);
    void     UploadBuffer(VkBuffer dst, const void* src, VkDeviceSize size);

    VkPhysicalDevice m_PhysDevice = VK_NULL_HANDLE;
    VkDevice         m_Device     = VK_NULL_HANDLE;
    VkRenderPass     m_RenderPass = VK_NULL_HANDLE;
    VkPipeline       m_Pipeline   = VK_NULL_HANDLE;
    VkPipelineLayout m_Layout     = VK_NULL_HANDLE;

    float m_DensityScale   = 1.0f;
    float m_LightIntensity = 2.0f;
    float m_Roughness      = 0.5f;

    std::unordered_map<std::string, GPUMesh> m_Meshes;
};

} // namespace LAEEB
