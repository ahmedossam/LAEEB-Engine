#include "ShaderCompiler.h"
#include "engine/core/Log.h"

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <regex>
#include <system_error>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <cstring>
#endif

namespace LAEEB {

    static std::filesystem::path s_SlangcPath;

    std::filesystem::path ShaderCompiler::FindSlangCompiler() {
        if (!s_SlangcPath.empty() && std::filesystem::exists(s_SlangcPath))
            return s_SlangcPath;

        // Check standard Vulkan SDK paths
        const char* vulkanSdk = std::getenv("VULKAN_SDK");
        if (vulkanSdk) {
            std::filesystem::path sdkPath = std::filesystem::path(vulkanSdk) / "Bin" / "slangc.exe";
            if (std::filesystem::exists(sdkPath)) {
                s_SlangcPath = sdkPath;
                return s_SlangcPath;
            }
        }

        std::filesystem::path explicitPath = "C:/VulkanSDK/1.4.357.0/Bin/slangc.exe";
        if (std::filesystem::exists(explicitPath)) {
            s_SlangcPath = explicitPath;
            return s_SlangcPath;
        }

        // Fallback to PATH
        s_SlangcPath = "slangc";
        return s_SlangcPath;
    }

    bool ShaderCompiler::IsSlangAvailable() {
        std::filesystem::path compiler = FindSlangCompiler();
        return !compiler.empty() && compiler != "slangc" && std::filesystem::exists(compiler);
    }

    void ShaderCompiler::Init() {
        std::filesystem::path compiler = FindSlangCompiler();
        if (IsSlangAvailable()) {
            LAEEB_LOG_INFO("ShaderCompiler initialized: HLSL (D3DCompile) + Slang (", compiler.string(), ")");
        } else {
            LAEEB_LOG_INFO("ShaderCompiler initialized: Native HLSL (D3DCompile). Optional Slang compiler not found.");
        }
    }

    void ShaderCompiler::Shutdown() {
        LAEEB_LOG_INFO("ShaderCompiler shutdown.");
    }

    static std::string QuotePath(const std::filesystem::path& path) {
        std::string s = path.string();
        return "\"" + s + "\"";
    }

    static bool ReadBinaryFile(const std::filesystem::path& path, std::vector<uint32_t>& outData) {
        std::ifstream file(path, std::ios::ate | std::ios::binary);
        if (!file.is_open()) return false;

        size_t fileSize = (size_t)file.tellg();
        if (fileSize % 4 != 0) return false;

        outData.resize(fileSize / 4);
        file.seekg(0);
        file.read(reinterpret_cast<char*>(outData.data()), fileSize);
        return true;
    }

    ShaderReflectionData ShaderCompiler::ReflectSlangSource(const std::string& source) {
        ShaderReflectionData refl;

        std::istringstream stream(source);
        std::string line;

        std::string currentGroup = "Parameters";
        float currentMin = 0.0f;
        float currentMax = 1.0f;
        bool hasRange = false;

        std::regex groupRegex(R"(\[UIGroup\(\s*\"([^\"]+)\"\s*\)\])");
        std::regex rangeRegex(R"(\[UIRange\(\s*([0-9\.\-]+)\s*,\s*([0-9\.\-]+)\s*\)\])");
        std::regex varRegex(R"((float|float2|float3|float4|int|bool)\s+([a-zA-Z0-9_]+)\s*=\s*([^;]+);)");

        while (std::getline(stream, line)) {
            std::smatch match;

            if (std::regex_search(line, match, groupRegex)) {
                currentGroup = match[1].str();
            }

            if (std::regex_search(line, match, rangeRegex)) {
                currentMin = std::stof(match[1].str());
                currentMax = std::stof(match[2].str());
                hasRange = true;
            }

            if (std::regex_search(line, match, varRegex)) {
                std::string typeStr = match[1].str();
                std::string varName = match[2].str();
                std::string valStr  = match[3].str();

                ShaderParameter param;
                param.Name = varName;
                param.Group = currentGroup;
                param.MinValue = hasRange ? currentMin : 0.0f;
                param.MaxValue = hasRange ? currentMax : 1.0f;

                if (typeStr == "float") {
                    param.Type = ShaderParamType::Float;
                    try { param.FloatVal = std::stof(valStr); } catch (...) { param.FloatVal = 0.0f; }
                    if (!hasRange) { param.MinValue = 0.0f; param.MaxValue = 10.0f; }
                } else if (typeStr == "float4" || typeStr == "float3") {
                    param.Type = (typeStr == "float4") ? ShaderParamType::Float4 : ShaderParamType::Float3;
                    param.Vec4Val = glm::vec4(1.0f);
                } else if (typeStr == "int") {
                    param.Type = ShaderParamType::Int;
                    try { param.IntVal = std::stoi(valStr); } catch (...) { param.IntVal = 0; }
                } else if (typeStr == "bool") {
                    param.Type = ShaderParamType::Bool;
                    param.BoolVal = (valStr.find("true") != std::string::npos);
                }

                refl.Parameters.push_back(param);
                hasRange = false;
            }
        }

        return refl;
    }

    CompilationResult ShaderCompiler::CompileHLSL(const std::string& source,
                                                  ShaderStage stage,
                                                  const std::string& entryPoint,
                                                  const std::string& filename) {
        CompilationResult result;
        if (source.empty()) {
            result.Success = false;
            result.ErrorLog = "HLSL source is empty.";
            return result;
        }

#ifdef _WIN32
        const char* targetProfile = "ps_5_0";
        if (stage == ShaderStage::Vertex)       targetProfile = "vs_5_0";
        else if (stage == ShaderStage::Compute) targetProfile = "cs_5_0";
        else if (stage == ShaderStage::Geometry) targetProfile = "gs_5_0";

        UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
#ifdef _DEBUG
        flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#else
        flags |= D3DCOMPILE_OPTIMIZATION_LEVEL3;
#endif

        Microsoft::WRL::ComPtr<ID3DBlob> shaderBlob;
        Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;

        HRESULT hr = D3DCompile(
            source.data(),
            source.size(),
            filename.c_str(),
            nullptr,
            D3D_COMPILE_STANDARD_FILE_INCLUDE,
            entryPoint.c_str(),
            targetProfile,
            flags,
            0,
            shaderBlob.GetAddressOf(),
            errorBlob.GetAddressOf()
        );

        if (errorBlob && errorBlob->GetBufferSize() > 0) {
            result.ErrorLog.assign(
                static_cast<const char*>(errorBlob->GetBufferPointer()),
                errorBlob->GetBufferSize()
            );
        }

        if (SUCCEEDED(hr) && shaderBlob) {
            result.Success = true;
            result.Dxil.resize(shaderBlob->GetBufferSize());
            std::memcpy(result.Dxil.data(), shaderBlob->GetBufferPointer(), shaderBlob->GetBufferSize());
            result.Reflection = ReflectSlangSource(source);
        } else {
            result.Success = false;
            if (result.ErrorLog.empty()) {
                result.ErrorLog = "D3DCompile failed for entry point '" + entryPoint + "' (" + targetProfile + ").";
            }
        }
#else
        (void)stage; (void)entryPoint; (void)filename;
        result.Success = false;
        result.ErrorLog = "D3DCompile HLSL compilation is only available on Windows.";
#endif
        return result;
    }

    CompilationResult ShaderCompiler::CompileGLSL(const std::string& source, ShaderStage /*stage*/, const std::string& /*filename*/) {
        CompilationResult result;
        if (source.empty()) {
            result.Success = false;
            result.ErrorLog = "GLSL Source was empty.";
            return result;
        }

        result.Success = true;
        result.Reflection.UniformBuffers.push_back("CameraUBO");
        return result;
    }

    CompilationResult ShaderCompiler::CompileSlang(const std::string& source, ShaderStage stage, const std::string& entryPoint, bool /*targetSpirV*/) {
        CompilationResult result;
        if (source.empty()) {
            result.Success = false;
            result.ErrorLog = "Slang source is empty.";
            return result;
        }

        std::filesystem::path compiler = FindSlangCompiler();
        std::filesystem::path tempDir = std::filesystem::temp_directory_path() / "laeeb_shaders";
        std::filesystem::create_directories(tempDir);

        std::filesystem::path srcFile = tempDir / "temp_input.slang";
        std::filesystem::path spvFile = tempDir / "temp_output.spv";
        std::filesystem::path errFile = tempDir / "temp_error.log";

        {
            std::ofstream out(srcFile);
            out << source;
        }

        std::string stageName = "fragment";
        if (stage == ShaderStage::Vertex) stageName = "vertex";
        else if (stage == ShaderStage::Compute) stageName = "compute";

        std::string cmd = QuotePath(compiler) + " " + QuotePath(srcFile) +
            " -target spirv -entry " + entryPoint +
            " -stage " + stageName +
            " -warnings-disable 31000 -warnings-disable 39019" +
            " -o " + QuotePath(spvFile) +
            " 2> " + QuotePath(errFile);

#ifdef _WIN32
        std::string winCmd = "\"" + cmd + "\"";
        int exitCode = std::system(winCmd.c_str());
#else
        int exitCode = std::system(cmd.c_str());
#endif

        // Read diagnostics log
        if (std::filesystem::exists(errFile)) {
            std::ifstream errIn(errFile);
            std::stringstream ss;
            ss << errIn.rdbuf();
            result.ErrorLog = ss.str();
        }

        if (exitCode == 0 && std::filesystem::exists(spvFile)) {
            if (ReadBinaryFile(spvFile, result.SpirV)) {
                result.Success = true;
                result.Reflection = ReflectSlangSource(source);
                LAEEB_LOG_INFO("Slang compilation succeeded for [", entryPoint, "] (", result.SpirV.size(), " SPIR-V words)");
            } else {
                result.Success = false;
                result.ErrorLog += "\nFailed to read compiled SPIR-V bytecode.";
            }
        } else {
            result.Success = false;
            if (result.ErrorLog.empty()) {
                result.ErrorLog = "Slang compiler exited with code " + std::to_string(exitCode);
            }
            LAEEB_LOG_WARN("Slang compilation failed: ", result.ErrorLog);
        }

        std::error_code ec;
        std::filesystem::remove(srcFile, ec);
        std::filesystem::remove(spvFile, ec);
        std::filesystem::remove(errFile, ec);

        return result;
    }

    SlangProgramBinary ShaderCompiler::CompileSlangFile(const std::filesystem::path& filepath,
                                                       const std::string& vertexEntry,
                                                       const std::string& fragmentEntry) {
        SlangProgramBinary program;

        std::ifstream in(filepath);
        if (!in.is_open()) {
            program.Success = false;
            program.ErrorLog = "Could not open Slang file: " + filepath.string();
            return program;
        }

        std::stringstream ss;
        ss << in.rdbuf();
        std::string source = ss.str();

        program.Reflection = ReflectSlangSource(source);

        // Compile Vertex stage
        CompilationResult vertRes = CompileSlang(source, ShaderStage::Vertex, vertexEntry, true);
        if (!vertRes.Success) {
            program.Success = false;
            program.ErrorLog = "[Vertex Error]\n" + vertRes.ErrorLog;
            return program;
        }
        program.VertexSpirV = std::move(vertRes.SpirV);

        // Compile Fragment stage
        CompilationResult fragRes = CompileSlang(source, ShaderStage::Fragment, fragmentEntry, true);
        if (!fragRes.Success) {
            program.Success = false;
            program.ErrorLog = "[Fragment Error]\n" + fragRes.ErrorLog;
            return program;
        }
        program.FragmentSpirV = std::move(fragRes.SpirV);

        program.Success = true;
        return program;
    }

    std::string ShaderCompiler::ResolvePermutations(const std::string& source, const std::vector<std::string>& activeFeatures) {
        std::ostringstream ss;
        for (const auto& feature : activeFeatures) {
            ss << "#define " << feature << " 1\n";
        }
        ss << source;
        return ss.str();
    }

} // namespace LAEEB
