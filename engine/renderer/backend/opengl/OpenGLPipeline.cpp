#include "engine/core/Log.h"
#include "engine/learning/graphics/GraphicsInspector.h"
#include "OpenGLPipeline.h"

namespace LAEEB {

    OpenGLPipeline::OpenGLPipeline(const GraphicsPipelineDesc& desc, RHIShaderRef vertexShader, RHIShaderRef pixelShader)
        : m_Desc(desc)
    {
        m_ProgramID = glCreateProgram();

        auto vs = std::static_pointer_cast<OpenGLShader>(vertexShader);
        auto fs = std::static_pointer_cast<OpenGLShader>(pixelShader);

        if (vs) glAttachShader(m_ProgramID, vs->GetHandle());
        if (fs) glAttachShader(m_ProgramID, fs->GetHandle());

        glLinkProgram(m_ProgramID);

        GLint isLinked = 0;
        glGetProgramiv(m_ProgramID, GL_LINK_STATUS, &isLinked);
        if (!isLinked) {
            char infoLog[512];
            glGetProgramInfoLog(m_ProgramID, 512, nullptr, infoLog);
            LAEEB_LOG_ERROR("Program Link Error (", desc.Name, "): ", infoLog);
        }

        glGenVertexArrays(1, &m_VAO);

        RHIEventRecord record;
        record.FrameNumber = GraphicsInspector::GetCurrentFrame();
        record.Type = RHIEventType::CreatePipeline;
        record.Name = desc.Name;
        record.HighLevelContext = "Device::CreateGraphicsPipeline";
        record.RHIOperation = "CreatePipeline (" + desc.Name + ")";
        record.OpenGLEquivalent = "glCreateProgram + glLinkProgram";
        record.VulkanEquivalent = "vkCreateGraphicsPipelines (VkGraphicsPipelineCreateInfo)";
        record.DX12Equivalent = "pDevice->CreateGraphicsPipelineState";
        record.PedagogicalInsight = "Graphics pipeline encapsulates shader program, rasterizer state, and blend configuration.";
        GraphicsInspector::RecordEvent(record);
    }

    OpenGLPipeline::~OpenGLPipeline()
    {
        if (m_VAO) glDeleteVertexArrays(1, &m_VAO);
        if (m_ProgramID) glDeleteProgram(m_ProgramID);
    }

    void OpenGLPipeline::Bind()
    {
        glUseProgram(m_ProgramID);
        glBindVertexArray(m_VAO);

        if (m_Desc.DepthTest) {
            glEnable(GL_DEPTH_TEST);
            glDepthMask(m_Desc.DepthWrite ? GL_TRUE : GL_FALSE);
        } else {
            glDisable(GL_DEPTH_TEST);
        }

        if (m_Desc.Cull == CullMode::None) {
            glDisable(GL_CULL_FACE);
        } else {
            glEnable(GL_CULL_FACE);
            glCullFace(m_Desc.Cull == CullMode::Front ? GL_FRONT : GL_BACK);
        }

        if (m_Desc.Wireframe) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        } else {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }

        RHIEventRecord record;
        record.FrameNumber = GraphicsInspector::GetCurrentFrame();
        record.Type = RHIEventType::BindPipeline;
        record.Name = m_Desc.Name;
        record.HighLevelContext = "Pipeline::Bind";
        record.RHIOperation = "BindPipeline (" + m_Desc.Name + ")";
        record.OpenGLEquivalent = "glUseProgram + glBindVertexArray + state calls";
        record.VulkanEquivalent = "vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline)";
        record.DX12Equivalent = "pCmdList->SetPipelineState(pPSO)";
        record.PedagogicalInsight = GraphicsInspector::ExplainPipelineBind(m_Desc.Name);
        GraphicsInspector::RecordEvent(record);
    }

} // namespace LAEEB
