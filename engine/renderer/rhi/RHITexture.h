#pragma once

#include "RHITypes.h"
#include <memory>

namespace LAEEB {

    class RHITexture {
    public:
        virtual ~RHITexture() = default;

        virtual const TextureDesc& GetDesc() const = 0;
        virtual uint32_t GetWidth() const = 0;
        virtual uint32_t GetHeight() const = 0;
        virtual void SetData(const void* pixels, size_t size) = 0;
        virtual void Bind(uint32_t slot = 0) = 0;
    };

    using RHITextureRef = std::shared_ptr<RHITexture>;

} // namespace LAEEB
