#pragma once

#include "engine/renderer/rhi/RHITexture.h"
#include "glad.h"

namespace LAEEB {

    class OpenGLTexture : public RHITexture {
    public:
        OpenGLTexture(const TextureDesc& desc);
        ~OpenGLTexture() override;

        const TextureDesc& GetDesc() const override { return m_Desc; }
        uint32_t GetWidth() const override { return m_Desc.Width; }
        uint32_t GetHeight() const override { return m_Desc.Height; }
        void SetData(const void* pixels, size_t size) override;
        void Bind(uint32_t slot = 0) override;

        GLuint GetHandle() const { return m_RendererID; }

    private:
        TextureDesc m_Desc;
        GLuint m_RendererID = 0;
        GLenum m_InternalFormat = GL_RGBA8;
        GLenum m_DataFormat = GL_RGBA;
    };

} // namespace LAEEB
