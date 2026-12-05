#pragma once

#include "RHIBuffer.h"
#include "RHITexture.h"
#include "RHIPipeline.h"
#include <memory>

namespace LAEEB {

    class RHICommandList {
    public:
        virtual ~RHICommandList() = default;

        virtual void Begin() = 0;
        virtual void End() = 0;

        virtual void Clear(float r, float g, float b, float a) = 0;

        virtual void SetPipeline(RHIPipelineRef pipeline) = 0;
        virtual void SetVertexBuffer(RHIBufferRef buffer, uint32_t binding = 0) = 0;
        virtual void SetIndexBuffer(RHIBufferRef buffer) = 0;
        virtual void SetTexture(RHITextureRef texture, uint32_t slot = 0) = 0;

        virtual void Draw(uint32_t vertexCount, uint32_t firstVertex = 0) = 0;
        virtual void DrawIndexed(uint32_t indexCount, uint32_t firstIndex = 0, int32_t vertexOffset = 0) = 0;
        virtual void Dispatch(uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ) = 0;
    };

    using RHICommandListRef = std::shared_ptr<RHICommandList>;

} // namespace LAEEB
