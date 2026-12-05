#pragma once

#include "engine/renderer/rhi/RHIDevice.h"
#include "glad.h"

namespace LAEEB {

    class OpenGLDevice : public RHIDevice {
    public:
        OpenGLDevice();
        ~OpenGLDevice() override;

        GraphicsBackend GetBackend() const override { return GraphicsBackend::OpenGL; }

        RHIBufferRef CreateBuffer(const BufferDesc& desc) override;
        RHITextureRef CreateTexture(const TextureDesc& desc) override;
        RHIShaderRef CreateShader(const ShaderDesc& desc) override;
        RHIPipelineRef CreateGraphicsPipeline(const GraphicsPipelineDesc& desc, RHIShaderRef vertexShader, RHIShaderRef pixelShader) override;
        RHICommandListRef CreateCommandList() override;

        void SubmitCommandList(RHICommandListRef cmdList) override;
        void WaitIdle() override;

    private:
        static bool s_GladInitialized;
    };

} // namespace LAEEB
