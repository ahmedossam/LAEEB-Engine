#pragma once

#include "engine/renderer/rhi/RHITypes.h"
#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace LAEEB {

    enum class RHIEventType {
        CreateBuffer,
        CreateTexture,
        UploadBuffer,
        CompileShader,
        CreatePipeline,
        BindPipeline,
        BindTexture,
        Draw,
        DrawIndexed,
        Dispatch,
        PipelineBarrier,
        Present
    };

    struct RHIEventRecord {
        uint64_t FrameNumber;
        RHIEventType Type;
        std::string Name;
        std::string HighLevelContext;    // e.g. "MeshRenderer::Draw()"
        std::string RHIOperation;        // e.g. "CommandList::DrawIndexed(36)"
        std::string OpenGLEquivalent;    // e.g. "glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0)"
        std::string VulkanEquivalent;    // e.g. "vkCmdDrawIndexed(cmd, 36, 1, 0, 0, 0)"
        std::string DX12Equivalent;      // e.g. "cmdList->DrawIndexedInstanced(36, 1, 0, 0, 0)"
        std::string PedagogicalInsight;  // e.g. "GPU reads 36 indices from index buffer to assemble 12 triangles."
    };

    class GraphicsInspector {
    public:
        static void Init();
        static void Shutdown();

        static void SetEnabled(bool enabled) { s_Enabled = enabled; }
        static bool IsEnabled() { return s_Enabled; }

        static void RecordEvent(const RHIEventRecord& record);
        static void BeginFrame(uint64_t frameNumber);
        static void EndFrame();

        static const std::vector<RHIEventRecord>& GetFrameEvents();
        static uint64_t GetCurrentFrame();

        // Educational lookup
        static std::string ExplainDrawIndexed(uint32_t indexCount, uint32_t instanceCount = 1);
        static std::string ExplainPipelineBind(const std::string& pipelineName);
        static std::string ExplainBufferUpload(size_t sizeInBytes, BufferUsage usage);

    private:
        static bool s_Enabled;
        static uint64_t s_CurrentFrame;
        static std::vector<RHIEventRecord> s_CurrentFrameEvents;
    };

} // namespace LAEEB
