#include "engine/learning/graphics/GraphicsInspector.h"

#include "OpenGLCommandList.h"
namespace LAEEB {

    void OpenGLCommandList::Begin() {
        // In OpenGL, commands execute on context, begin marks frame command recording
    }

    void OpenGLCommandList::Clear(float r, float g, float b, float a) {
        glClearColor(r, g, b, a);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    }

    void OpenGLCommandList::End() {
        // End of recording
    }

    void OpenGLCommandList::SetPipeline(RHIPipelineRef pipeline) {
        m_CurrentPipeline = pipeline;
        if (m_CurrentPipeline) {
            m_CurrentPipeline->Bind();
        }
    }

    void OpenGLCommandList::SetVertexBuffer(RHIBufferRef buffer, uint32_t binding) {
        (void)binding;
        m_CurrentVertexBuffer = buffer;
        if (buffer) {
            auto glBuf = std::static_pointer_cast<OpenGLBuffer>(buffer);
            glBindBuffer(GL_ARRAY_BUFFER, glBuf->GetHandle());
            // Standard layout: Position(3f) + Normal(3f) + TexCoord(2f)
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
            glEnableVertexAttribArray(2);
            glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        }
    }

    void OpenGLCommandList::SetIndexBuffer(RHIBufferRef buffer) {
        m_CurrentIndexBuffer = buffer;
        if (buffer) {
            auto glBuf = std::static_pointer_cast<OpenGLBuffer>(buffer);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, glBuf->GetHandle());
        }
    }

    void OpenGLCommandList::SetTexture(RHITextureRef texture, uint32_t slot) {
        if (texture) {
            texture->Bind(slot);
        }
    }

    void OpenGLCommandList::Draw(uint32_t vertexCount, uint32_t firstVertex) {
        glDrawArrays(GL_TRIANGLES, firstVertex, vertexCount);

        RHIEventRecord record;
        record.FrameNumber = GraphicsInspector::GetCurrentFrame();
        record.Type = RHIEventType::Draw;
        record.Name = "Draw";
        record.HighLevelContext = "Renderer::Draw";
        record.RHIOperation = "Draw [Vertices: " + std::to_string(vertexCount) + "]";
        record.OpenGLEquivalent = "glDrawArrays(GL_TRIANGLES, " + std::to_string(firstVertex) + ", " + std::to_string(vertexCount) + ")";
        record.VulkanEquivalent = "vkCmdDraw(cmd, " + std::to_string(vertexCount) + ", 1, " + std::to_string(firstVertex) + ", 0)";
        record.DX12Equivalent = "pCmdList->DrawInstanced(" + std::to_string(vertexCount) + ", 1, " + std::to_string(firstVertex) + ", 0)";
        record.PedagogicalInsight = "GPU processes vertex buffer linearly without index re-use.";
        GraphicsInspector::RecordEvent(record);
    }

    void OpenGLCommandList::DrawIndexed(uint32_t indexCount, uint32_t firstIndex, int32_t vertexOffset) {
        if (vertexOffset != 0) {
            glDrawElementsBaseVertex(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, (void*)(firstIndex * sizeof(uint32_t)), vertexOffset);
        } else {
            glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, (void*)(firstIndex * sizeof(uint32_t)));
        }

        RHIEventRecord record;
        record.FrameNumber = GraphicsInspector::GetCurrentFrame();
        record.Type = RHIEventType::DrawIndexed;
        record.Name = "DrawIndexed";
        record.HighLevelContext = "Renderer::DrawIndexed";
        record.RHIOperation = "DrawIndexed [Indices: " + std::to_string(indexCount) + "]";
        record.OpenGLEquivalent = "glDrawElements(GL_TRIANGLES, " + std::to_string(indexCount) + ", GL_UNSIGNED_INT, offset)";
        record.VulkanEquivalent = "vkCmdDrawIndexed(cmd, " + std::to_string(indexCount) + ", 1, " + std::to_string(firstIndex) + ", " + std::to_string(vertexOffset) + ", 0)";
        record.DX12Equivalent = "pCmdList->DrawIndexedInstanced(" + std::to_string(indexCount) + ", 1, " + std::to_string(firstIndex) + ", " + std::to_string(vertexOffset) + ", 0)";
        record.PedagogicalInsight = GraphicsInspector::ExplainDrawIndexed(indexCount);
        GraphicsInspector::RecordEvent(record);
    }

    void OpenGLCommandList::Dispatch(uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ) {
        glDispatchCompute(groupCountX, groupCountY, groupCountZ);

        RHIEventRecord record;
        record.FrameNumber = GraphicsInspector::GetCurrentFrame();
        record.Type = RHIEventType::Dispatch;
        record.Name = "Dispatch";
        record.HighLevelContext = "Compute::Dispatch";
        record.RHIOperation = "Dispatch [" + std::to_string(groupCountX) + "x" + std::to_string(groupCountY) + "x" + std::to_string(groupCountZ) + "]";
        record.OpenGLEquivalent = "glDispatchCompute(" + std::to_string(groupCountX) + ", " + std::to_string(groupCountY) + ", " + std::to_string(groupCountZ) + ")";
        record.VulkanEquivalent = "vkCmdDispatch(cmd, " + std::to_string(groupCountX) + ", " + std::to_string(groupCountY) + ", " + std::to_string(groupCountZ) + ")";
        record.DX12Equivalent = "pCmdList->Dispatch(" + std::to_string(groupCountX) + ", " + std::to_string(groupCountY) + ", " + std::to_string(groupCountZ) + ")";
        record.PedagogicalInsight = "Compute dispatch launched across 3D grid of thread groups.";
        GraphicsInspector::RecordEvent(record);
    }

} // namespace LAEEB
