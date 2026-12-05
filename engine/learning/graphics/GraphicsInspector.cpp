#include "GraphicsInspector.h"
#include "engine/core/Log.h"
#include <sstream>

namespace LAEEB {

    bool GraphicsInspector::s_Enabled = true;
    uint64_t GraphicsInspector::s_CurrentFrame = 0;
    std::vector<RHIEventRecord> GraphicsInspector::s_CurrentFrameEvents;

    void GraphicsInspector::Init() {
        LAEEB_LOG_INFO("Graphics Inspector (LEARN Mode) initialized.");
        s_CurrentFrameEvents.reserve(1024);
    }

    void GraphicsInspector::Shutdown() {
        LAEEB_LOG_INFO("Graphics Inspector shutdown.");
        s_CurrentFrameEvents.clear();
    }

    void GraphicsInspector::BeginFrame(uint64_t frameNumber) {
        s_CurrentFrame = frameNumber;
        s_CurrentFrameEvents.clear();
    }

    void GraphicsInspector::EndFrame() {
        // Frame concluded; events ready for UI / telemetry inspection
    }

    void GraphicsInspector::RecordEvent(const RHIEventRecord& record) {
        if (!s_Enabled) return;
        s_CurrentFrameEvents.push_back(record);
    }

    const std::vector<RHIEventRecord>& GraphicsInspector::GetFrameEvents() {
        return s_CurrentFrameEvents;
    }

    uint64_t GraphicsInspector::GetCurrentFrame() {
        return s_CurrentFrame;
    }

    std::string GraphicsInspector::ExplainDrawIndexed(uint32_t indexCount, uint32_t instanceCount) {
        std::ostringstream ss;
        ss << "DrawIndexed Command:\n"
           << " - Primitive Assembly: GPU reads " << indexCount << " vertex indices from bound Element/Index Buffer.\n"
           << " - Vertex Count assembled: " << (indexCount / 3) << " triangles.\n"
           << " - Instances: " << instanceCount << ".\n"
           << " - API Comparison:\n"
           << "   * OpenGL: glDrawElementsInstanced(GL_TRIANGLES, " << indexCount << ", GL_UNSIGNED_INT, 0, " << instanceCount << ")\n"
           << "   * Vulkan: vkCmdDrawIndexed(cmd, " << indexCount << ", " << instanceCount << ", 0, 0, 0)\n"
           << "   * DX12:   pCmdList->DrawIndexedInstanced(" << indexCount << ", " << instanceCount << ", 0, 0, 0)\n"
           << " - GPU Impact: Vertex cache hit rate depends on triangle ordering and index locality.";
        return ss.str();
    }

    std::string GraphicsInspector::ExplainPipelineBind(const std::string& pipelineName) {
        std::ostringstream ss;
        ss << "Pipeline Binding (" << pipelineName << "):\n"
           << " - State Machine Update: Rasterizer, Depth-Stencil, Blend state, and Shaders are bound.\n"
           << " - API Comparison:\n"
           << "   * OpenGL: Multiple state calls (glUseProgram, glEnable(GL_DEPTH_TEST), glCullFace, etc.)\n"
           << "   * Vulkan: Monolithic vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline)\n"
           << "   * DX12:   Monolithic pCmdList->SetPipelineState(pPSO)\n"
           << " - GPU Impact: Vulkan and DX12 avoid driver compilation pauses at draw time by precompiling monolithic PSOs.";
        return ss.str();
    }

    std::string GraphicsInspector::ExplainBufferUpload(size_t sizeInBytes, BufferUsage usage) {
        std::ostringstream ss;
        ss << "Buffer Allocation / Upload:\n"
           << " - Size: " << sizeInBytes << " bytes.\n"
           << " - Usage: " << ((usage & BufferUsage::Vertex) ? "Vertex " : "")
           << ((usage & BufferUsage::Index) ? "Index " : "")
           << ((usage & BufferUsage::Uniform) ? "Uniform " : "") << "\n"
           << " - API Comparison:\n"
           << "   * OpenGL: glNamedBufferStorage / glBufferData (driver manages memory placement)\n"
           << "   * Vulkan: vkCreateBuffer + vkAllocateMemory (explicit host-visible or device-local memory)\n"
           << "   * DX12:   pDevice->CreateCommittedResource (Default vs Upload heap)\n"
           << " - GPU Impact: Device-local VRAM yields max memory bandwidth; host-visible memory enables fast CPU streaming.";
        return ss.str();
    }

} // namespace LAEEB
