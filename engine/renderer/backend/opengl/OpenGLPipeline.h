#pragma once

#include "engine/renderer/rhi/RHIPipeline.h"
#include "OpenGLShader.h"
#include "glad.h"

namespace LAEEB {

    class OpenGLPipeline : public RHIPipeline {
    public:
        OpenGLPipeline(const GraphicsPipelineDesc& desc, RHIShaderRef vertexShader, RHIShaderRef pixelShader);
        ~OpenGLPipeline() override;

        const GraphicsPipelineDesc& GetDesc() const override { return m_Desc; }
        void Bind() override;

        GLuint GetProgramID() const { return m_ProgramID; }

    private:
        GraphicsPipelineDesc m_Desc;
        GLuint m_ProgramID = 0;
        GLuint m_VAO = 0;
    };

} // namespace LAEEB
