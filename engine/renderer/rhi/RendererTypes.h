#ifndef RENDERER_TYPES_H
#define RENDERER_TYPES_H

#include <cstdint>

enum class GraphicsAPI { OpenGL, Direct3D12, Metal };
enum class ShaderLanguage { GLSL, HLSL, Slang };

template <typename Tag>
struct ResourceHandle
{
    std::uint32_t index = 0;
    std::uint32_t generation = 0;
    explicit operator bool() const { return generation != 0; }
    friend bool operator==(ResourceHandle a, ResourceHandle b)
    {
        return a.index == b.index && a.generation == b.generation;
    }
};

using BufferHandle = ResourceHandle<struct BufferTag>;
using TextureHandle = ResourceHandle<struct TextureTag>;
using ShaderHandle = ResourceHandle<struct ShaderTag>;
using PipelineHandle = ResourceHandle<struct PipelineTag>;

#endif
