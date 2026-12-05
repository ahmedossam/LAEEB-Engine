#pragma once

#include "engine/renderer/rhi/RHIDevice.h"
#include <vulkan/vulkan.h>

namespace LAEEB {

    class VulkanDevice : public RHIDevice {
    public:
        VulkanDevice();
        ~VulkanDevice() override;

        GraphicsBackend GetBackend() const override { return GraphicsBackend::Vulkan; }

        RHIBufferRef CreateBuffer(const BufferDesc& desc) override;
        RHITextureRef CreateTexture(const TextureDesc& desc) override;
        RHIShaderRef CreateShader(const ShaderDesc& desc) override;
        RHIPipelineRef CreateGraphicsPipeline(const GraphicsPipelineDesc& desc, RHIShaderRef vertexShader, RHIShaderRef pixelShader) override;
        RHICommandListRef CreateCommandList() override;

        void SubmitCommandList(RHICommandListRef cmdList) override;
        void WaitIdle() override;

    private:
        VkInstance m_Instance = VK_NULL_HANDLE;
        VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
        VkDevice m_LogicalDevice = VK_NULL_HANDLE;
        VkQueue m_GraphicsQueue = VK_NULL_HANDLE;
        VkCommandPool m_CommandPool = VK_NULL_HANDLE;
    };

} // namespace LAEEB
