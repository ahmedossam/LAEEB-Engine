#pragma once

#include "RHITypes.h"
#include <memory>

namespace LAEEB {

    class RHIBuffer {
    public:
        virtual ~RHIBuffer() = default;

        virtual const BufferDesc& GetDesc() const = 0;
        virtual size_t GetSize() const = 0;
        virtual void SetData(const void* data, size_t size, size_t offset = 0) = 0;
        virtual void* Map() = 0;
        virtual void Unmap() = 0;
    };

    using RHIBufferRef = std::shared_ptr<RHIBuffer>;

} // namespace LAEEB
