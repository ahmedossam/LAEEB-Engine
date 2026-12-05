#pragma once

#include "RHITypes.h"
#include <memory>

namespace LAEEB {

    class RHIShader {
    public:
        virtual ~RHIShader() = default;

        virtual const ShaderDesc& GetDesc() const = 0;
        virtual ShaderStage GetStage() const = 0;
    };

    using RHIShaderRef = std::shared_ptr<RHIShader>;

    class RHIPipeline {
    public:
        virtual ~RHIPipeline() = default;

        virtual const GraphicsPipelineDesc& GetDesc() const = 0;
        virtual void Bind() = 0;
    };

    using RHIPipelineRef = std::shared_ptr<RHIPipeline>;

} // namespace LAEEB
