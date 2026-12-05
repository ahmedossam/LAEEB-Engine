#pragma once

#include "engine/renderer/rhi/RHIPipeline.h"
#include "glad.h"

namespace LAEEB {

    class OpenGLShader : public RHIShader {
    public:
        OpenGLShader(const ShaderDesc& desc);
        ~OpenGLShader() override;

        const ShaderDesc& GetDesc() const override { return m_Desc; }
        ShaderStage GetStage() const override { return m_Desc.Stage; }

        GLuint GetHandle() const { return m_ShaderID; }

    private:
        ShaderDesc m_Desc;
        GLuint m_ShaderID = 0;
    };

} // namespace LAEEB
