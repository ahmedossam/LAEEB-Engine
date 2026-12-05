#include "engine/learning/graphics/GraphicsInspector.h"
#include "engine/core/LAEEBMemory.h"
#include "OpenGLTexture.h"

namespace LAEEB {

    OpenGLTexture::OpenGLTexture(const TextureDesc& desc)
        : m_Desc(desc)
    {
        switch (desc.Format) {
            case TextureFormat::RGBA8_UNORM:
            case TextureFormat::RGBA8_SRGB:
                m_InternalFormat = GL_RGBA8;
                m_DataFormat = GL_RGBA;
                break;
            case TextureFormat::RGB8_UNORM:
                m_InternalFormat = GL_RGB8;
                m_DataFormat = GL_RGB;
                break;
            case TextureFormat::RGBA16F:
                m_InternalFormat = GL_RGBA16F;
                m_DataFormat = GL_RGBA;
                break;
            case TextureFormat::RGBA32F:
                m_InternalFormat = GL_RGBA32F;
                m_DataFormat = GL_RGBA;
                break;
            case TextureFormat::Depth24Stencil8:
                m_InternalFormat = GL_DEPTH24_STENCIL8;
                m_DataFormat = GL_DEPTH_STENCIL;
                break;
            default:
                m_InternalFormat = GL_RGBA8;
                m_DataFormat = GL_RGBA;
                break;
        }

        glGenTextures(1, &m_RendererID);
        glBindTexture(GL_TEXTURE_2D, m_RendererID);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        glTexImage2D(GL_TEXTURE_2D, 0, m_InternalFormat, desc.Width, desc.Height, 0, m_DataFormat, GL_UNSIGNED_BYTE, nullptr);

        size_t approxSize = desc.Width * desc.Height * 4;
        Memory::TrackAlloc(approxSize);

        RHIEventRecord record;
        record.FrameNumber = GraphicsInspector::GetCurrentFrame();
        record.Type = RHIEventType::CreateTexture;
        record.Name = desc.Name;
        record.HighLevelContext = "Device::CreateTexture";
        record.RHIOperation = "CreateTexture [" + std::to_string(desc.Width) + "x" + std::to_string(desc.Height) + "]";
        record.OpenGLEquivalent = "glGenTextures + glTexImage2D";
        record.VulkanEquivalent = "vkCreateImage + vkAllocateMemory + vkCreateImageView";
        record.DX12Equivalent = "pDevice->CreateCommittedResource (TEXTURE2D)";
        record.PedagogicalInsight = "Allocated 2D texture memory surface.";
        GraphicsInspector::RecordEvent(record);
    }

    OpenGLTexture::~OpenGLTexture()
    {
        if (m_RendererID) {
            glDeleteTextures(1, &m_RendererID);
            Memory::TrackFree(m_Desc.Width * m_Desc.Height * 4);
        }
    }

    void OpenGLTexture::SetData(const void* pixels, size_t size)
    {
        glBindTexture(GL_TEXTURE_2D, m_RendererID);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_Desc.Width, m_Desc.Height, m_DataFormat, GL_UNSIGNED_BYTE, pixels);
    }

    void OpenGLTexture::Bind(uint32_t slot)
    {
        glActiveTexture(GL_TEXTURE0 + slot);
        glBindTexture(GL_TEXTURE_2D, m_RendererID);

        RHIEventRecord record;
        record.FrameNumber = GraphicsInspector::GetCurrentFrame();
        record.Type = RHIEventType::BindTexture;
        record.Name = m_Desc.Name;
        record.HighLevelContext = "Texture::Bind(slot=" + std::to_string(slot) + ")";
        record.RHIOperation = "BindTexture";
        record.OpenGLEquivalent = "glActiveTexture(GL_TEXTURE" + std::to_string(slot) + ") + glBindTexture(GL_TEXTURE_2D, id)";
        record.VulkanEquivalent = "vkCmdBindDescriptorSets (CombinedImageSampler)";
        record.DX12Equivalent = "pCmdList->SetGraphicsRootDescriptorTable (SRV)";
        record.PedagogicalInsight = "Texture bound to hardware texture unit slot " + std::to_string(slot) + ".";
        GraphicsInspector::RecordEvent(record);
    }

} // namespace LAEEB
