#pragma once

#include "RHITypes.h"
#include "RHIBuffer.h"
#include "RHITexture.h"
#include "RHIPipeline.h"
#include "RHICommandList.h"
#include <memory>

namespace LAEEB {

    class RHIDevice {
    public:
        virtual ~RHIDevice() = default;

        virtual GraphicsBackend GetBackend() const = 0;

        virtual RHIBufferRef CreateBuffer(const BufferDesc& desc) = 0;
        virtual RHITextureRef CreateTexture(const TextureDesc& desc) = 0;
        virtual RHIShaderRef CreateShader(const ShaderDesc& desc) = 0;
        virtual RHIPipelineRef CreateGraphicsPipeline(const GraphicsPipelineDesc& desc, RHIShaderRef vertexShader, RHIShaderRef pixelShader) = 0;
        virtual RHICommandListRef CreateCommandList() = 0;

        virtual void SubmitCommandList(RHICommandListRef cmdList) = 0;
        virtual void WaitIdle() = 0;

        // Static factory to initialize backend
        static std::shared_ptr<RHIDevice> Create(GraphicsBackend backend = GraphicsBackend::OpenGL);
    };

    using RHIDeviceRef = std::shared_ptr<RHIDevice>;

} // namespace LAEEB
