#ifndef I_RENDERER_H
#define I_RENDERER_H

#include <cstddef>
#include <string_view>
#include "RendererTypes.h"

struct BufferDescription
{
    std::size_t size = 0;
    bool dynamic = false;
    std::string_view debugName;
};

class IRenderer
{
public:
    virtual ~IRenderer() = default;
    virtual GraphicsAPI API() const = 0;
    virtual BufferHandle CreateBuffer(const BufferDescription& description, const void* initialData) = 0;
    virtual void UpdateBuffer(BufferHandle handle, std::size_t offset, const void* data, std::size_t size) = 0;
    virtual void DestroyBuffer(BufferHandle handle) = 0;
    virtual void BeginFrame() = 0;
    virtual void EndFrame() = 0;
};

#endif
