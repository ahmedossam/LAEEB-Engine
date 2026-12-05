#include "engine/core/Log.h"
#include "engine/learning/graphics/GraphicsInspector.h"
#include "OpenGLShader.h"

namespace LAEEB {

    OpenGLShader::OpenGLShader(const ShaderDesc& desc)
        : m_Desc(desc)
    {
        GLenum glStage = GL_VERTEX_SHADER;
        if (desc.Stage == ShaderStage::Fragment) glStage = GL_FRAGMENT_SHADER;
        else if (desc.Stage == ShaderStage::Compute) glStage = GL_COMPUTE_SHADER;

        m_ShaderID = glCreateShader(glStage);
        const char* src = desc.Source.c_str();
        glShaderSource(m_ShaderID, 1, &src, nullptr);
        glCompileShader(m_ShaderID);

        GLint success;
        glGetShaderiv(m_ShaderID, GL_COMPILE_STATUS, &success);
        if (!success) {
            char infoLog[512];
            glGetShaderInfoLog(m_ShaderID, 512, nullptr, infoLog);
            LAEEB_LOG_ERROR("Shader Compilation Failed (", desc.Name, "): ", infoLog);
        }

        RHIEventRecord record;
        record.FrameNumber = GraphicsInspector::GetCurrentFrame();
        record.Type = RHIEventType::CompileShader;
        record.Name = desc.Name;
        record.HighLevelContext = "Shader::Compile";
        record.RHIOperation = "CompileShader (" + desc.Name + ")";
        record.OpenGLEquivalent = "glCreateShader + glCompileShader";
        record.VulkanEquivalent = "glslangValidator / slangc -> SPIR-V -> vkCreateShaderModule";
        record.DX12Equivalent = "dxc.exe -> DXIL -> D3D12_SHADER_BYTECODE";
        record.PedagogicalInsight = "OpenGL driver compiles text GLSL into GPU ISA at runtime. Vulkan & DX12 use precompiled bytecode (SPIR-V / DXIL).";
        GraphicsInspector::RecordEvent(record);
    }

    OpenGLShader::~OpenGLShader()
    {
        if (m_ShaderID) {
            glDeleteShader(m_ShaderID);
        }
    }

} // namespace LAEEB
