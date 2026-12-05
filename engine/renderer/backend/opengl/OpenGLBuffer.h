#pragma once

#include "engine/renderer/rhi/RHIBuffer.h"
#include "glad.h"

namespace LAEEB {

    class OpenGLBuffer : public RHIBuffer {
    public:
        OpenGLBuffer(const BufferDesc& desc);
        ~OpenGLBuffer() override;

        const BufferDesc& GetDesc() const override { return m_Desc; }
        size_t GetSize() const override { return m_Desc.Size; }
        void SetData(const void* data, size_t size, size_t offset = 0) override;
        void* Map() override;
        void Unmap() override;

        GLuint GetHandle() const { return m_RendererID; }
        GLenum GetGLTarget() const { return m_Target; }

    private:
        BufferDesc m_Desc;
        GLuint m_RendererID = 0;
        GLenum m_Target = GL_ARRAY_BUFFER;
    };

} // namespace LAEEB
