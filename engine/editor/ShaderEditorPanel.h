#pragma once

#include "engine/shader/ShaderCompiler.h"
#include <imgui.h>
#include <string>
#include <vector>
#include <functional>
#include <filesystem>

namespace LAEEB::Editor {

class ShaderEditorPanel {
public:
    ShaderEditorPanel();

    void Draw();

    void LoadShaderFile(const std::filesystem::path& path);
    void CompileCurrentShader();

    // Callbacks
    void SetOnShaderCompiled(std::function<void(const std::vector<uint32_t>& vert,
                                                const std::vector<uint32_t>& frag,
                                                const ShaderReflectionData& refl)> callback) {
        m_OnShaderCompiled = std::move(callback);
    }

    void SetOnHLSLCompiled(std::function<void(const std::vector<uint8_t>& vsBytecode,
                                              const std::vector<uint8_t>& psBytecode,
                                              const ShaderReflectionData& refl)> callback) {
        m_OnHLSLCompiled = std::move(callback);
    }

    void SetOnParameterChanged(std::function<void(float densityScale, float lightIntensity, float roughness)> callback) {
        m_OnParameterChanged = std::move(callback);
    }

    const ShaderReflectionData& GetReflection() const { return m_Reflection; }

private:
    std::filesystem::path m_CurrentPath;
    std::string           m_SourceCode;
    std::vector<char>     m_TextBuffer;
    std::string           m_Diagnostics;
    bool                  m_LastCompileSuccess = true;
    bool                  m_HasCompiledOnce    = false;

    ShaderReflectionData  m_Reflection;
    std::vector<uint32_t> m_LastVertexSpirV;
    std::vector<uint32_t> m_LastFragmentSpirV;
    std::vector<uint8_t>  m_LastVertexDXBC;
    std::vector<uint8_t>  m_LastPixelDXBC;

    std::function<void(const std::vector<uint32_t>&, const std::vector<uint32_t>&, const ShaderReflectionData&)> m_OnShaderCompiled;
    std::function<void(const std::vector<uint8_t>&, const std::vector<uint8_t>&, const ShaderReflectionData&)>   m_OnHLSLCompiled;
    std::function<void(float, float, float)> m_OnParameterChanged;
};

} // namespace LAEEB::Editor
