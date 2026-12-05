#include "ShaderEditorPanel.h"
#include "engine/core/Log.h"

#include <imgui.h>
#include <fstream>
#include <sstream>
#include <cstring>
#include <algorithm>

namespace LAEEB::Editor {

ShaderEditorPanel::ShaderEditorPanel() {
    m_TextBuffer.resize(1024 * 128, 0); // 128KB buffer for live shader code

    std::filesystem::path hlslPath = "assets/shaders/scene/scene_mesh.hlsl";
    if (std::filesystem::exists(hlslPath)) {
        LoadShaderFile(hlslPath);
    } else {
        std::filesystem::path defaultPath = "assets/shaders/scene/scene_mesh.slang";
        if (std::filesystem::exists(defaultPath)) {
            LoadShaderFile(defaultPath);
        } else {
            std::filesystem::path altPath = "assets/shaders/material/unified_pbr.slang";
            if (std::filesystem::exists(altPath)) {
                LoadShaderFile(altPath);
            }
        }
    }
}

void ShaderEditorPanel::LoadShaderFile(const std::filesystem::path& path) {
    m_CurrentPath = path;
    std::ifstream in(path);
    if (in.is_open()) {
        std::stringstream ss;
        ss << in.rdbuf();
        m_SourceCode = ss.str();

        if (m_TextBuffer.size() < m_SourceCode.size() + 1024) {
            m_TextBuffer.resize(m_SourceCode.size() + 4096, 0);
        }
        std::fill(m_TextBuffer.begin(), m_TextBuffer.end(), 0);
        std::memcpy(m_TextBuffer.data(), m_SourceCode.data(), m_SourceCode.size());

        m_Reflection = ShaderCompiler::ReflectSlangSource(m_SourceCode);
        LAEEB_LOG_INFO("ShaderEditorPanel: Loaded shader ", path.string());
    } else {
        LAEEB_LOG_WARN("ShaderEditorPanel: Could not open ", path.string());
    }
}

void ShaderEditorPanel::CompileCurrentShader() {
    m_SourceCode = std::string(m_TextBuffer.data());
    if (m_SourceCode.empty()) return;

    m_HasCompiledOnce = true;
    m_Diagnostics.clear();

    const bool isHLSL = (m_CurrentPath.extension() == ".hlsl") || m_OnHLSLCompiled != nullptr;

    if (isHLSL && m_CurrentPath.extension() != ".slang") {
        CompilationResult vsRes = ShaderCompiler::CompileHLSL(m_SourceCode, ShaderStage::Vertex, "VSMain", m_CurrentPath.filename().string());
        CompilationResult psRes = ShaderCompiler::CompileHLSL(m_SourceCode, ShaderStage::Fragment, "PSMain", m_CurrentPath.filename().string());

        if (vsRes.Success && psRes.Success) {
            m_LastCompileSuccess = true;
            m_LastVertexDXBC     = std::move(vsRes.Dxil);
            m_LastPixelDXBC      = std::move(psRes.Dxil);
            m_Reflection         = ShaderCompiler::ReflectSlangSource(m_SourceCode);
            m_Diagnostics        = "[SUCCESS] HLSL SM 5.0 compiled into DirectX 11 DXBC.\n"
                                   "Vertex Shader: " + std::to_string(m_LastVertexDXBC.size()) + " bytes.\n"
                                   "Pixel Shader:  " + std::to_string(m_LastPixelDXBC.size()) + " bytes.\n"
                                   "Reflected parameters: " + std::to_string(m_Reflection.Parameters.size()) + " discovered.";

            LAEEB_LOG_INFO("ShaderEditorPanel: HLSL compilation succeeded. Hot-reloading DX11 pipeline.");
            if (m_OnHLSLCompiled) {
                m_OnHLSLCompiled(m_LastVertexDXBC, m_LastPixelDXBC, m_Reflection);
            }
        } else {
            m_LastCompileSuccess = false;
            std::stringstream ss;
            ss << "[HLSL COMPILATION FAILED - Last working shader preserved in viewport]\n\n";
            if (!vsRes.Success) ss << "=== Vertex Stage (VSMain) ===\n" << vsRes.ErrorLog << "\n\n";
            if (!psRes.Success) ss << "=== Pixel Stage (PSMain) ===\n"  << psRes.ErrorLog << "\n";
            m_Diagnostics = ss.str();
            LAEEB_LOG_WARN("ShaderEditorPanel: HLSL compilation failed. Keeping last working shader.");
        }
        return;
    }

    // Optional Slang -> SPIR-V compilation path
    CompilationResult vertRes = ShaderCompiler::CompileSlang(m_SourceCode, ShaderStage::Vertex, "vertexMain", true);
    CompilationResult fragRes = ShaderCompiler::CompileSlang(m_SourceCode, ShaderStage::Fragment, "fragmentMain", true);

    if (vertRes.Success && fragRes.Success) {
        m_LastCompileSuccess = true;
        m_LastVertexSpirV   = std::move(vertRes.SpirV);
        m_LastFragmentSpirV = std::move(fragRes.SpirV);
        m_Reflection        = ShaderCompiler::ReflectSlangSource(m_SourceCode);
        m_Diagnostics       = "[SUCCESS] Slang shader compiled successfully into Vulkan SPIR-V.\n"
                              "Vertex SPIR-V: " + std::to_string(m_LastVertexSpirV.size()) + " words.\n"
                              "Fragment SPIR-V: " + std::to_string(m_LastFragmentSpirV.size()) + " words.\n"
                              "Reflected parameters: " + std::to_string(m_Reflection.Parameters.size()) + " discovered.";

        LAEEB_LOG_INFO("ShaderEditorPanel: Compilation succeeded. Hot-reloading pipeline.");

        if (m_OnShaderCompiled) {
            m_OnShaderCompiled(m_LastVertexSpirV, m_LastFragmentSpirV, m_Reflection);
        }
    } else {
        m_LastCompileSuccess = false;
        std::stringstream ss;
        ss << "[COMPILATION FAILED - Last working shader preserved in viewport]\n\n";
        if (!vertRes.Success) {
            ss << "=== Vertex Stage Errors ===\n" << vertRes.ErrorLog << "\n\n";
        }
        if (!fragRes.Success) {
            ss << "=== Fragment Stage Errors ===\n" << fragRes.ErrorLog << "\n";
        }
        m_Diagnostics = ss.str();
        LAEEB_LOG_WARN("ShaderEditorPanel: Shader compilation failed. Keeping last working shader.");
    }
}

void ShaderEditorPanel::Draw() {
    ImGui::Begin("Shader Workbench");

    // Top Toolbar
    if (ImGui::Button("Compile & Apply (F5)")) {
        CompileCurrentShader();
    }
    ImGui::SameLine();
    if (ImGui::Button("Save to Disk")) {
        m_SourceCode = std::string(m_TextBuffer.data());
        std::ofstream out(m_CurrentPath);
        if (out.is_open()) {
            out << m_SourceCode;
            LAEEB_LOG_INFO("Shader saved: ", m_CurrentPath.string());
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Revert to File")) {
        LoadShaderFile(m_CurrentPath);
    }

    ImGui::SameLine();
    ImGui::TextDisabled("| File:");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "%s", m_CurrentPath.filename().string().c_str());

    ImGui::SameLine(ImGui::GetWindowWidth() - 200.0f);
    if (m_HasCompiledOnce) {
        if (m_LastCompileSuccess) {
            ImGui::TextColored(ImVec4(0.2f, 0.9f, 0.3f, 1.0f), "[SUCCESS: Active]");
        } else {
            ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "[FAILED: Fallback]");
        }
    } else {
        ImGui::TextDisabled("[Not compiled]");
    }

    ImGui::Separator();

    // Tabs: Source Code, Reflected Parameters, Generated SPIR-V, Diagnostics
    if (ImGui::BeginTabBar("ShaderWorkbenchTabs")) {

        // TAB 1: Live Source Editor
        if (ImGui::BeginTabItem("Slang Source")) {
            ImVec2 avail = ImGui::GetContentRegionAvail();
            avail.y -= 100.0f; // Leave space for quick diagnostics below

            ImGuiInputTextFlags flags = ImGuiInputTextFlags_AllowTabInput;
            ImGui::InputTextMultiline("##ShaderSource", m_TextBuffer.data(), m_TextBuffer.size(), avail, flags);

            ImGui::Separator();
            ImGui::TextDisabled("Quick Diagnostics:");
            if (!m_Diagnostics.empty()) {
                ImVec4 diagColor = m_LastCompileSuccess ? ImVec4(0.3f, 0.85f, 0.4f, 1.0f) : ImVec4(1.0f, 0.35f, 0.35f, 1.0f);
                ImGui::TextColored(diagColor, "%s", m_Diagnostics.c_str());
            } else {
                ImGui::TextDisabled("No compile errors. Press 'Compile & Apply' to test modifications.");
            }

            ImGui::EndTabItem();
        }

        // TAB 2: Reflected Parameters (Live Viewport Controls)
        if (ImGui::BeginTabItem("Artistic Parameters")) {
            ImGui::TextDisabled("Slang reflection discovered %d parameters:", static_cast<int>(m_Reflection.Parameters.size()));
            ImGui::Spacing();

            std::unordered_map<std::string, std::vector<ShaderParameter*>> groups;
            for (auto& param : m_Reflection.Parameters) {
                groups[param.Group].push_back(&param);
            }

            bool anyChanged = false;
            float densityVal = 1.0f;
            float lightVal   = 2.0f;
            float roughVal   = 0.5f;

            for (auto& [groupName, params] : groups) {
                if (ImGui::CollapsingHeader(groupName.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
                    for (auto* p : params) {
                        ImGui::PushID(p->Name.c_str());
                        if (p->Type == ShaderParamType::Float) {
                            if (ImGui::SliderFloat(p->Name.c_str(), &p->FloatVal, p->MinValue, p->MaxValue, "%.2f")) {
                                anyChanged = true;
                            }
                        } else if (p->Type == ShaderParamType::Float4 || p->Type == ShaderParamType::Color4) {
                            if (ImGui::ColorEdit4(p->Name.c_str(), &p->Vec4Val.x)) {
                                anyChanged = true;
                            }
                        } else if (p->Type == ShaderParamType::Int) {
                            if (ImGui::DragInt(p->Name.c_str(), &p->IntVal)) {
                                anyChanged = true;
                            }
                        } else if (p->Type == ShaderParamType::Bool) {
                            if (ImGui::Checkbox(p->Name.c_str(), &p->BoolVal)) {
                                anyChanged = true;
                            }
                        }

                        if (p->Name == "densityScale")   densityVal = p->FloatVal;
                        if (p->Name == "lightIntensity") lightVal   = p->FloatVal;
                        if (p->Name == "roughness")      roughVal   = p->FloatVal;

                        ImGui::PopID();
                    }
                }
            }

            if (anyChanged && m_OnParameterChanged) {
                m_OnParameterChanged(densityVal, lightVal, roughVal);
            }

            ImGui::EndTabItem();
        }

        // TAB 3: Generated SPIR-V Viewer
        if (ImGui::BeginTabItem("Generated SPIR-V")) {
            ImGui::Text("Vertex Stage Bytecode:   %zu words (%zu bytes)",
                m_LastVertexSpirV.size(), m_LastVertexSpirV.size() * sizeof(uint32_t));
            ImGui::Text("Fragment Stage Bytecode: %zu words (%zu bytes)",
                m_LastFragmentSpirV.size(), m_LastFragmentSpirV.size() * sizeof(uint32_t));
            ImGui::Separator();

            if (m_LastVertexSpirV.empty() && m_LastFragmentSpirV.empty()) {
                ImGui::TextDisabled("Compile the shader to inspect generated SPIR-V bytecode.");
            } else {
                ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "SPIR-V Header Magic: 0x07230203 (Vulkan SPIR-V standard)");
                ImGui::Spacing();
                ImGui::Text("Target Execution Model: GLSL.std.450 / Vulkan 1.2+");
                ImGui::Text("EntryPoint 1: vertexMain   [Stage: Vertex]");
                ImGui::Text("EntryPoint 2: fragmentMain [Stage: Fragment]");
            }
            ImGui::EndTabItem();
        }

        // TAB 4: Full Diagnostics Log
        if (ImGui::BeginTabItem("Diagnostics")) {
            if (ImGui::Button("Clear Diagnostics")) {
                m_Diagnostics.clear();
            }
            ImGui::Separator();

            ImGui::BeginChild("DiagnosticsScroll");
            if (!m_Diagnostics.empty()) {
                ImVec4 col = m_LastCompileSuccess ? ImVec4(0.3f, 0.85f, 0.4f, 1.0f) : ImVec4(1.0f, 0.35f, 0.35f, 1.0f);
                ImGui::TextColored(col, "%s", m_Diagnostics.c_str());
            } else {
                ImGui::TextDisabled("No diagnostic messages.");
            }
            ImGui::EndChild();

            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    ImGui::End();
}

} // namespace LAEEB::Editor
