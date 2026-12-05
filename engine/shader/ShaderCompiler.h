#pragma once

#include "engine/renderer/rhi/RHITypes.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <filesystem>
#include <glm.hpp>

namespace LAEEB {

    enum class ShaderParamType {
        Float,
        Float2,
        Float3,
        Float4,
        Color3,
        Color4,
        Int,
        Bool
    };

    struct ShaderParameter {
        std::string     Name;
        std::string     Group = "General";
        ShaderParamType Type  = ShaderParamType::Float;
        float           MinValue = 0.0f;
        float           MaxValue = 1.0f;

        float           FloatVal = 0.0f;
        glm::vec4       Vec4Val  = glm::vec4(1.0f);
        int             IntVal   = 0;
        bool            BoolVal  = false;
    };

    struct ShaderReflectionData {
        std::vector<std::string>     UniformBuffers;
        std::vector<std::string>     SampledTextures;
        std::vector<std::string>     StorageBuffers;
        std::vector<ShaderParameter> Parameters;
        uint32_t LocalSizeX = 1;
        uint32_t LocalSizeY = 1;
        uint32_t LocalSizeZ = 1;
    };

    struct CompilationResult {
        bool                  Success = false;
        std::string           ErrorLog;
        std::vector<uint32_t> SpirV;
        std::vector<uint8_t>  Dxil;
        ShaderReflectionData  Reflection;
    };

    struct SlangProgramBinary {
        bool                  Success = false;
        std::string           ErrorLog;
        std::vector<uint32_t> VertexSpirV;
        std::vector<uint32_t> FragmentSpirV;
        ShaderReflectionData  Reflection;
    };

    class ShaderCompiler {
    public:
        static void Init();
        static void Shutdown();

        // Compile native HLSL (SM 5.0 DXBC via D3DCompile on Windows)
        static CompilationResult CompileHLSL(const std::string& source,
                                             ShaderStage stage,
                                             const std::string& entryPoint,
                                             const std::string& filename = "shader.hlsl");

        // Compile GLSL to SPIR-V
        static CompilationResult CompileGLSL(const std::string& source, ShaderStage stage, const std::string& filename = "");

        // Compile single Slang stage to SPIR-V (or HLSL when targetSpirV == false)
        static CompilationResult CompileSlang(const std::string& source, ShaderStage stage, const std::string& entryPoint, bool targetSpirV = true);

        // Returns true if slangc is available on this machine
        static bool IsSlangAvailable();

        // Compile complete Slang shader (vertex + fragment) from file with reflection
        static SlangProgramBinary CompileSlangFile(const std::filesystem::path& filepath,
                                                  const std::string& vertexEntry = "vertexMain",
                                                  const std::string& fragmentEntry = "fragmentMain");

        // Parse shader attributes and reflection from Slang source
        static ShaderReflectionData ReflectSlangSource(const std::string& source);

        // Permutation resolver
        static std::string ResolvePermutations(const std::string& source, const std::vector<std::string>& activeFeatures);

    private:
        static std::filesystem::path FindSlangCompiler();
    };

} // namespace LAEEB
