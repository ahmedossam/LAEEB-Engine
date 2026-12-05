#include "engine/learning/graphics/GraphicsInspector.h"
#include "engine/core/LAEEBMemory.h"
#include "OpenGLBuffer.h"

namespace LAEEB {

    OpenGLBuffer::OpenGLBuffer(const BufferDesc& desc)
        : m_Desc(desc)
    {
        if (desc.Usage & BufferUsage::Index) {
            m_Target = GL_ELEMENT_ARRAY_BUFFER;
        } else if (desc.Usage & BufferUsage::Uniform) {
            m_Target = GL_UNIFORM_BUFFER;
        } else if (desc.Usage & BufferUsage::Storage) {
            m_Target = GL_SHADER_STORAGE_BUFFER;
        } else {
            m_Target = GL_ARRAY_BUFFER;
        }

        glGenBuffers(1, &m_RendererID);
        glBindBuffer(m_Target, m_RendererID);
        glBufferData(m_Target, desc.Size, nullptr, desc.HostVisible ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);

        Memory::TrackAlloc(desc.Size);

        RHIEventRecord record;
        record.FrameNumber = GraphicsInspector::GetCurrentFrame();
        record.Type = RHIEventType::CreateBuffer;
        record.Name = desc.Name;
        record.HighLevelContext = "Device::CreateBuffer(" + desc.Name + ")";
        record.RHIOperation = "CreateBuffer [Size: " + std::to_string(desc.Size) + "]";
        record.OpenGLEquivalent = "glGenBuffers(1, &id); glBufferData(" + std::to_string(desc.Size) + ")";
        record.VulkanEquivalent = "vkCreateBuffer + vkAllocateMemory";
        record.DX12Equivalent = "pDevice->CreateCommittedResource";
        record.PedagogicalInsight = GraphicsInspector::ExplainBufferUpload(desc.Size, desc.Usage);
        GraphicsInspector::RecordEvent(record);
    }

    OpenGLBuffer::~OpenGLBuffer()
    {
        if (m_RendererID) {
            glDeleteBuffers(1, &m_RendererID);
            Memory::TrackFree(m_Desc.Size);
        }
    }

    void OpenGLBuffer::SetData(const void* data, size_t size, size_t offset)
    {
        glBindBuffer(m_Target, m_RendererID);
        glBufferSubData(m_Target, offset, size, data);

        RHIEventRecord record;
        record.FrameNumber = GraphicsInspector::GetCurrentFrame();
        record.Type = RHIEventType::UploadBuffer;
        record.Name = m_Desc.Name;
        record.HighLevelContext = "Buffer::SetData";
        record.RHIOperation = "UploadBuffer [Size: " + std::to_string(size) + "]";
        record.OpenGLEquivalent = "glBufferSubData";
        record.VulkanEquivalent = "vkMapMemory / vkCmdCopyBuffer (staging)";
        record.DX12Equivalent = "memcpy to Upload Heap / CopyBufferRegion";
        record.PedagogicalInsight = "Host memory is transferred across PCIe bus to GPU buffer.";
        GraphicsInspector::RecordEvent(record);
    }

    void* OpenGLBuffer::Map()
    {
        glBindBuffer(m_Target, m_RendererID);
        return glMapBuffer(m_Target, GL_WRITE_ONLY);
    }

    void OpenGLBuffer::Unmap()
    {
        glBindBuffer(m_Target, m_RendererID);
        glUnmapBuffer(m_Target);
    }

} // namespace LAEEB
