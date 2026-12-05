#pragma once

#include "engine/renderer/rhi/RHICommandList.h"
#include "OpenGLPipeline.h"
#include "OpenGLBuffer.h"
#include "OpenGLTexture.h"

namespace LAEEB {

    class OpenGLCommandList : public RHICommandList {
    public:
        OpenGLCommandList() = default;
        ~OpenGLCommandList() override = default;

        void Begin() override;
        void End() override;

        void Clear(float r, float g, float b, float a) override;

        void SetPipeline(RHIPipelineRef pipeline) override;
        void SetVertexBuffer(RHIBufferRef buffer, uint32_t binding = 0) override;
        void SetIndexBuffer(RHIBufferRef buffer) override;
        void SetTexture(RHITextureRef texture, uint32_t slot = 0) override;

        void Draw(uint32_t vertexCount, uint32_t firstVertex = 0) override;
        void DrawIndexed(uint32_t indexCount, uint32_t firstIndex = 0, int32_t vertexOffset = 0) override;
        void Dispatch(uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ) override;

    private:
        RHIPipelineRef m_CurrentPipeline;
        RHIBufferRef m_CurrentVertexBuffer;
        RHIBufferRef m_CurrentIndexBuffer;
    };

} // namespace LAEEB
