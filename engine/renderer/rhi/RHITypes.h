#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace LAEEB {

    enum class GraphicsBackend {
        None = 0,
        OpenGL,
        Vulkan,
        DirectX11,
        DirectX12
    };

    enum class BufferUsage {
        Vertex = 1 << 0,
        Index = 1 << 1,
        Uniform = 1 << 2,
        Storage = 1 << 3,
        TransferSrc = 1 << 4,
        TransferDst = 1 << 5
    };

    inline BufferUsage operator|(BufferUsage a, BufferUsage b) {
        return static_cast<BufferUsage>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
    }

    inline bool operator&(BufferUsage a, BufferUsage b) {
        return (static_cast<uint32_t>(a) & static_cast<uint32_t>(b)) != 0;
    }

    enum class TextureFormat {
        Unknown = 0,
        RGBA8_UNORM,
        RGBA8_SRGB,
        RGBA16F,
        RGBA32F,
        RGB8_UNORM,
        R32F,
        Depth24Stencil8,
        Depth32F
    };

    enum class TextureUsage {
        Sampled = 1 << 0,
        Storage = 1 << 1,
        RenderTarget = 1 << 2,
        DepthStencil = 1 << 3
    };

    inline TextureUsage operator|(TextureUsage a, TextureUsage b) {
        return static_cast<TextureUsage>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
    }

    enum class ShaderStage {
        Vertex = 1 << 0,
        Fragment = 1 << 1,
        Compute = 1 << 2,
        Geometry = 1 << 3,
        Mesh = 1 << 4,
        Task = 1 << 5
    };

    enum class PrimitiveTopology {
        Triangles = 0,
        Lines,
        Points,
        TriangleStrip
    };

    enum class CullMode {
        None = 0,
        Front,
        Back,
        FrontAndBack
    };

    struct BufferDesc {
        std::string Name;
        size_t Size = 0;
        BufferUsage Usage = BufferUsage::Vertex;
        bool HostVisible = false;
    };

    struct TextureDesc {
        std::string Name;
        uint32_t Width = 1;
        uint32_t Height = 1;
        uint32_t Depth = 1;
        uint32_t MipLevels = 1;
        TextureFormat Format = TextureFormat::RGBA8_UNORM;
        TextureUsage Usage = TextureUsage::Sampled;
    };

    struct ShaderDesc {
        std::string Name;
        ShaderStage Stage = ShaderStage::Vertex;
        std::string Source;
        std::vector<uint32_t> SpirVBinary;
        std::string EntryPoint = "main";
    };

    struct GraphicsPipelineDesc {
        std::string Name;
        PrimitiveTopology Topology = PrimitiveTopology::Triangles;
        CullMode Cull = CullMode::Back;
        bool DepthTest = true;
        bool DepthWrite = true;
        bool Wireframe = false;
    };

    struct ComputePipelineDesc {
        std::string Name;
    };

} // namespace LAEEB
