#include "DX11SceneRenderer.h"

#ifdef _WIN32
#include "engine/core/Log.h"
#include "engine/shader/ShaderCompiler.h"

#include <d3dcompiler.h>
#include <gtc/matrix_transform.hpp>
#include <fstream>
#include <sstream>
#include <cstring>

namespace LAEEB {

    namespace {
        const char* kFallbackSceneHLSL = R"HLSL(
cbuffer SceneConstants : register(b0) {
    float4x4 ViewProj;
    float4x4 Model;
    float4   Color;
    float4   LightDirAndIntensity;
    float4   CameraPosAndRoughness;
    float4   ArtisticParams;
};

struct VSInput {
    float3 Position : POSITION;
    float3 Normal   : NORMAL;
    float2 UV       : TEXCOORD0;
};

struct PSInput {
    float4 Position : SV_POSITION;
    float3 WorldPos : TEXCOORD0;
    float3 Normal   : TEXCOORD1;
    float2 UV       : TEXCOORD2;
};

PSInput VSMain(VSInput input) {
    PSInput output;
    float4 worldPos = mul(Model, float4(input.Position, 1.0f));
    output.Position = mul(ViewProj, worldPos);
    output.WorldPos = worldPos.xyz;
    output.Normal   = normalize(mul((float3x3)Model, input.Normal));
    output.UV       = input.UV;
    return output;
}

float4 PSMain(PSInput input) : SV_TARGET {
    float3 N = normalize(input.Normal);
    float3 L = normalize(-LightDirAndIntensity.xyz);
    float3 V = normalize(CameraPosAndRoughness.xyz - input.WorldPos);
    float3 H = normalize(L + V);

    float ndl = max(dot(N, L), 0.0f);
    float halfLambert = ndl * 0.5f + 0.5f;
    float roughness = clamp(CameraPosAndRoughness.w, 0.05f, 1.0f);
    float specPower = lerp(96.0f, 8.0f, roughness);
    float spec = pow(max(dot(N, H), 0.0f), specPower) * (1.0f - roughness) * 0.45f;

    float lightScale = LightDirAndIntensity.w * 0.5f;
    float3 lit = Color.rgb * (0.22f + halfLambert * 0.78f * lightScale) + float3(spec, spec, spec) * lightScale;
    return float4(saturate(lit), Color.a);
}
)HLSL";
    }

    DX11SceneRenderer::DX11SceneRenderer(ID3D11Device* device, ID3D11DeviceContext* context)
        : m_Device(device), m_Context(context)
    {
        CreateStatesAndConstantBuffer();
        LoadDefaultShader();
    }

    void DX11SceneRenderer::CreateStatesAndConstantBuffer() {
        // Dynamic constant buffer updated per draw call
        D3D11_BUFFER_DESC cbDesc{};
        cbDesc.ByteWidth      = sizeof(DX11SceneConstants);
        cbDesc.Usage          = D3D11_USAGE_DYNAMIC;
        cbDesc.BindFlags      = D3D11_BIND_CONSTANT_BUFFER;
        cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(m_Device->CreateBuffer(&cbDesc, nullptr, m_ConstantBuffer.GetAddressOf()))) {
            LAEEB_LOG_ERROR("DX11SceneRenderer: Failed to create constant buffer.");
        }

        // Solid rasterizer state (no culling so grid strips and double-sided meshes render cleanly)
        D3D11_RASTERIZER_DESC rsDesc{};
        rsDesc.FillMode              = D3D11_FILL_SOLID;
        rsDesc.CullMode              = D3D11_CULL_NONE;
        rsDesc.FrontCounterClockwise = TRUE;
        rsDesc.DepthClipEnable       = TRUE;
        m_Device->CreateRasterizerState(&rsDesc, m_RasterizerSolid.GetAddressOf());

        rsDesc.FillMode = D3D11_FILL_WIREFRAME;
        m_Device->CreateRasterizerState(&rsDesc, m_RasterizerWireframe.GetAddressOf());

        // Depth-stencil state
        D3D11_DEPTH_STENCIL_DESC dsDesc{};
        dsDesc.DepthEnable    = TRUE;
        dsDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
        dsDesc.DepthFunc      = D3D11_COMPARISON_LESS_EQUAL;
        m_Device->CreateDepthStencilState(&dsDesc, m_DepthStencilState.GetAddressOf());

        // 2048x2048 Directional Shadow Map (R32_TYPELESS -> D32_FLOAT DSV + R32_FLOAT SRV)
        D3D11_TEXTURE2D_DESC smDesc{};
        smDesc.Width            = 2048;
        smDesc.Height           = 2048;
        smDesc.MipLevels        = 1;
        smDesc.ArraySize        = 1;
        smDesc.Format           = DXGI_FORMAT_R32_TYPELESS;
        smDesc.SampleDesc.Count = 1;
        smDesc.Usage            = D3D11_USAGE_DEFAULT;
        smDesc.BindFlags        = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
        if (SUCCEEDED(m_Device->CreateTexture2D(&smDesc, nullptr, m_ShadowTex.GetAddressOf()))) {
            D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
            dsvDesc.Format        = DXGI_FORMAT_D32_FLOAT;
            dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
            m_Device->CreateDepthStencilView(m_ShadowTex.Get(), &dsvDesc, m_ShadowDSV.GetAddressOf());

            D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
            srvDesc.Format                    = DXGI_FORMAT_R32_FLOAT;
            srvDesc.ViewDimension             = D3D11_SRV_DIMENSION_TEXTURE2D;
            srvDesc.Texture2D.MipLevels       = 1;
            m_Device->CreateShaderResourceView(m_ShadowTex.Get(), &srvDesc, m_ShadowSRV.GetAddressOf());
        }

        D3D11_SAMPLER_DESC ssDesc{};
        ssDesc.Filter         = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
        ssDesc.AddressU       = D3D11_TEXTURE_ADDRESS_BORDER;
        ssDesc.AddressV       = D3D11_TEXTURE_ADDRESS_BORDER;
        ssDesc.AddressW       = D3D11_TEXTURE_ADDRESS_BORDER;
        ssDesc.BorderColor[0] = 1.0f;
        ssDesc.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
        m_Device->CreateSamplerState(&ssDesc, m_ShadowSampler.GetAddressOf());

        // Atmospheric Sky pipeline
        struct alignas(16) SkyCB { glm::mat4 InvVP; glm::vec4 CamPos; glm::vec4 SunDir; };
        D3D11_BUFFER_DESC skyCbDesc{};
        skyCbDesc.ByteWidth      = sizeof(SkyCB);
        skyCbDesc.Usage          = D3D11_USAGE_DYNAMIC;
        skyCbDesc.BindFlags      = D3D11_BIND_CONSTANT_BUFFER;
        skyCbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        m_Device->CreateBuffer(&skyCbDesc, nullptr, m_SkyCB.GetAddressOf());

        D3D11_DEPTH_STENCIL_DESC skyDs{};
        skyDs.DepthEnable    = FALSE;
        skyDs.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        m_Device->CreateDepthStencilState(&skyDs, m_SkyDepthState.GetAddressOf());

        std::ifstream skyIn("assets/shaders/scene/sky.hlsl");
        if (skyIn.is_open()) {
            std::stringstream skySS;
            skySS << skyIn.rdbuf();
            auto svs = ShaderCompiler::CompileHLSL(skySS.str(), ShaderStage::Vertex,   "VSMain", "sky.hlsl");
            auto sps = ShaderCompiler::CompileHLSL(skySS.str(), ShaderStage::Fragment, "PSMain", "sky.hlsl");
            if (svs.Success && sps.Success) {
                m_Device->CreateVertexShader(svs.Dxil.data(), svs.Dxil.size(), nullptr, m_SkyVS.GetAddressOf());
                m_Device->CreatePixelShader(sps.Dxil.data(), sps.Dxil.size(), nullptr, m_SkyPS.GetAddressOf());
            }
        }
    }

    void DX11SceneRenderer::LoadDefaultShader() {
        std::ifstream file("assets/shaders/scene/scene_mesh.hlsl");
        std::string source;
        if (file.is_open()) {
            std::stringstream ss;
            ss << file.rdbuf();
            source = ss.str();
        } else {
            source = kFallbackSceneHLSL;
        }

        std::string errLog;
        if (!RecreatePipelineFromHLSL(source, &errLog)) {
            LAEEB_LOG_WARN("DX11SceneRenderer: Default HLSL file failed, using built-in fallback. ", errLog);
            RecreatePipelineFromHLSL(kFallbackSceneHLSL, nullptr);
        }
    }

    void DX11SceneRenderer::RegisterMesh(const std::string& name, const MeshData& data) {
        if (!m_Device || data.Vertices.empty() || data.Indices.empty()) return;

        DX11GPUMesh gpuMesh;
        gpuMesh.IndexCount = static_cast<uint32_t>(data.Indices.size());

        D3D11_BUFFER_DESC vbDesc{};
        vbDesc.ByteWidth = static_cast<UINT>(data.Vertices.size() * sizeof(Vertex));
        vbDesc.Usage     = D3D11_USAGE_IMMUTABLE;
        vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        D3D11_SUBRESOURCE_DATA vbData{ data.Vertices.data(), 0, 0 };
        if (FAILED(m_Device->CreateBuffer(&vbDesc, &vbData, gpuMesh.VertexBuffer.GetAddressOf()))) {
            LAEEB_LOG_ERROR("DX11SceneRenderer: Failed to create vertex buffer for mesh ", name);
            return;
        }

        D3D11_BUFFER_DESC ibDesc{};
        ibDesc.ByteWidth = static_cast<UINT>(data.Indices.size() * sizeof(uint32_t));
        ibDesc.Usage     = D3D11_USAGE_IMMUTABLE;
        ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
        D3D11_SUBRESOURCE_DATA ibData{ data.Indices.data(), 0, 0 };
        if (FAILED(m_Device->CreateBuffer(&ibDesc, &ibData, gpuMesh.IndexBuffer.GetAddressOf()))) {
            LAEEB_LOG_ERROR("DX11SceneRenderer: Failed to create index buffer for mesh ", name);
            return;
        }

        m_Meshes[name] = std::move(gpuMesh);
        LAEEB_LOG_INFO("DX11SceneRenderer: Registered mesh '", name, "' (", data.Vertices.size(), " verts, ", gpuMesh.IndexCount, " indices)");
    }

    bool DX11SceneRenderer::RecreatePipelineFromHLSL(const std::string& hlslSource, std::string* outErrorLog) {
        auto vsRes = ShaderCompiler::CompileHLSL(hlslSource, ShaderStage::Vertex, "VSMain");
        if (!vsRes.Success) {
            if (outErrorLog) *outErrorLog = "[Vertex HLSL Error]\n" + vsRes.ErrorLog;
            return false;
        }

        auto psRes = ShaderCompiler::CompileHLSL(hlslSource, ShaderStage::Fragment, "PSMain");
        if (!psRes.Success) {
            if (outErrorLog) *outErrorLog = "[Pixel HLSL Error]\n" + psRes.ErrorLog;
            return false;
        }

        return RecreatePipelineFromBytecode(vsRes.Dxil, psRes.Dxil, outErrorLog);
    }

    bool DX11SceneRenderer::RecreatePipelineFromBytecode(const std::vector<uint8_t>& vsBytecode,
                                                         const std::vector<uint8_t>& psBytecode,
                                                         std::string* outErrorLog) {
        if (!m_Device || vsBytecode.empty() || psBytecode.empty()) {
            if (outErrorLog) *outErrorLog = "Empty shader bytecode.";
            return false;
        }

        Microsoft::WRL::ComPtr<ID3D11VertexShader> newVS;
        Microsoft::WRL::ComPtr<ID3D11PixelShader>  newPS;
        Microsoft::WRL::ComPtr<ID3D11InputLayout>  newLayout;

        if (FAILED(m_Device->CreateVertexShader(vsBytecode.data(), vsBytecode.size(), nullptr, newVS.GetAddressOf()))) {
            if (outErrorLog) *outErrorLog = "CreateVertexShader failed.";
            return false;
        }

        if (FAILED(m_Device->CreatePixelShader(psBytecode.data(), psBytecode.size(), nullptr, newPS.GetAddressOf()))) {
            if (outErrorLog) *outErrorLog = "CreatePixelShader failed.";
            return false;
        }

        const D3D11_INPUT_ELEMENT_DESC layoutDesc[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, Position), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, Normal),   D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, offsetof(Vertex, UV),       D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };

        if (FAILED(m_Device->CreateInputLayout(
                layoutDesc,
                static_cast<UINT>(sizeof(layoutDesc) / sizeof(layoutDesc[0])),
                vsBytecode.data(),
                vsBytecode.size(),
                newLayout.GetAddressOf()))) {
            if (outErrorLog) *outErrorLog = "CreateInputLayout failed (vertex semantics must be POSITION, NORMAL, TEXCOORD0).";
            return false;
        }

        m_VertexShader = std::move(newVS);
        m_PixelShader  = std::move(newPS);
        m_InputLayout  = std::move(newLayout);
        LAEEB_LOG_INFO("DX11SceneRenderer: HLSL pipeline active (", vsBytecode.size(), "B VS, ", psBytecode.size(), "B PS)");
        return true;
    }

    void DX11SceneRenderer::BeginShadowPass() {
        if (!m_Context || !m_ShadowDSV || !m_VertexShader) return;

        // Unbind shadow SRV before binding as DSV
        ID3D11ShaderResourceView* nullSRV = nullptr;
        m_Context->PSSetShaderResources(0, 1, &nullSRV);

        glm::vec3 ldir = glm::length(m_LightDir) > 1e-4f ? glm::normalize(m_LightDir) : glm::vec3(-0.45f, -0.82f, -0.35f);
        glm::vec3 lightPos = -ldir * 16.0f;
        glm::mat4 lightView = glm::lookAt(lightPos, glm::vec3(0.0f, 0.5f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 lightProj = glm::orthoRH_ZO(-14.0f, 14.0f, -14.0f, 14.0f, 1.0f, 40.0f);
        m_LightViewProj = lightProj * lightView;

        m_Context->OMSetRenderTargets(0, nullptr, m_ShadowDSV.Get());
        m_Context->ClearDepthStencilView(m_ShadowDSV.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);

        D3D11_VIEWPORT vp{ 0.0f, 0.0f, 2048.0f, 2048.0f, 0.0f, 1.0f };
        m_Context->RSSetViewports(1, &vp);
        m_Context->PSSetShader(nullptr, nullptr, 0);
        m_Context->RSSetState(m_RasterizerSolid.Get());
        m_Context->OMSetDepthStencilState(m_DepthStencilState.Get(), 0);
    }

    void DX11SceneRenderer::DrawShadow(const std::string& meshName, const glm::mat4& model) {
        if (!m_Context || !m_VertexShader || !m_InputLayout) return;
        auto it = m_Meshes.find(meshName);
        if (it == m_Meshes.end()) return;
        const DX11GPUMesh& mesh = it->second;

        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (SUCCEEDED(m_Context->Map(m_ConstantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
            DX11SceneConstants cb{};
            cb.ViewProj      = m_LightViewProj;
            cb.Model         = model;
            cb.LightViewProj = m_LightViewProj;
            std::memcpy(mapped.pData, &cb, sizeof(cb));
            m_Context->Unmap(m_ConstantBuffer.Get(), 0);
        }

        UINT stride = sizeof(Vertex), offset = 0;
        ID3D11Buffer* vb = mesh.VertexBuffer.Get();
        ID3D11Buffer* cb = m_ConstantBuffer.Get();
        m_Context->IASetInputLayout(m_InputLayout.Get());
        m_Context->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
        m_Context->IASetIndexBuffer(mesh.IndexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);
        m_Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        m_Context->VSSetShader(m_VertexShader.Get(), nullptr, 0);
        m_Context->VSSetConstantBuffers(0, 1, &cb);
        m_Context->DrawIndexed(mesh.IndexCount, 0, 0);
    }

    void DX11SceneRenderer::EndShadowPass() {
        if (!m_Context) return;
        m_Context->OMSetRenderTargets(0, nullptr, nullptr);
    }

    void DX11SceneRenderer::DrawSky(const glm::mat4& viewProj) {
        if (!m_Context || !m_SkyVS || !m_SkyPS || !m_SkyCB) return;
        struct alignas(16) SkyCB { glm::mat4 InvVP; glm::vec4 CamPos; glm::vec4 SunDir; };
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (SUCCEEDED(m_Context->Map(m_SkyCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
            SkyCB cb{};
            cb.InvVP  = glm::inverse(viewProj);
            cb.CamPos = glm::vec4(m_CameraPos, 1.0f);
            cb.SunDir = glm::vec4(m_LightDir, m_LightIntensity);
            std::memcpy(mapped.pData, &cb, sizeof(cb));
            m_Context->Unmap(m_SkyCB.Get(), 0);
        }
        ID3D11Buffer* cb = m_SkyCB.Get();
        m_Context->IASetInputLayout(nullptr);
        m_Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        m_Context->VSSetShader(m_SkyVS.Get(), nullptr, 0);
        m_Context->PSSetShader(m_SkyPS.Get(), nullptr, 0);
        m_Context->PSSetConstantBuffers(0, 1, &cb);
        m_Context->RSSetState(m_RasterizerSolid.Get());
        m_Context->OMSetDepthStencilState(m_SkyDepthState.Get(), 0);
        m_Context->Draw(3, 0);
    }

    void DX11SceneRenderer::Draw(const std::string& meshName,
                                 const glm::mat4& model,
                                 const glm::vec4& color,
                                 const glm::mat4& viewProj,
                                 float /*elapsedTime*/,
                                 float metallic,
                                 float roughnessOverride,
                                 float emissive) {
        if (!m_Context || !m_VertexShader || !m_PixelShader || !m_InputLayout) return;

        auto it = m_Meshes.find(meshName);
        if (it == m_Meshes.end()) return;
        const DX11GPUMesh& mesh = it->second;

        // Upload constant buffer (both GLM and HLSL float4x4 are column-major by default)
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (SUCCEEDED(m_Context->Map(m_ConstantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
            DX11SceneConstants cb{};
            cb.ViewProj              = viewProj;
            cb.Model                 = model;
            cb.LightViewProj         = m_LightViewProj;
            cb.Color                 = color;
            cb.LightDirAndIntensity  = glm::vec4(m_LightDir, m_LightIntensity);
            cb.CameraPosAndRoughness = glm::vec4(m_CameraPos, roughnessOverride >= 0.0f ? roughnessOverride : m_Roughness);
            cb.ArtisticParams        = glm::vec4(m_DensityScale, static_cast<float>(m_StyleMode), metallic, emissive);
            cb.PointLightPosRadius   = m_PointLightPosRadius;
            cb.PointLightColorInt    = m_PointLightColorInt;
            std::memcpy(mapped.pData, &cb, sizeof(cb));
            m_Context->Unmap(m_ConstantBuffer.Get(), 0);
        }

        UINT stride = sizeof(Vertex);
        UINT offset = 0;
        ID3D11Buffer* vb = mesh.VertexBuffer.Get();
        ID3D11Buffer* cb = m_ConstantBuffer.Get();
        ID3D11ShaderResourceView* smSRV = m_ShadowSRV.Get();
        ID3D11SamplerState*       smSmp = m_ShadowSampler.Get();

        m_Context->IASetInputLayout(m_InputLayout.Get());
        m_Context->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
        m_Context->IASetIndexBuffer(mesh.IndexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);
        m_Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        m_Context->VSSetShader(m_VertexShader.Get(), nullptr, 0);
        m_Context->VSSetConstantBuffers(0, 1, &cb);
        m_Context->PSSetShader(m_PixelShader.Get(), nullptr, 0);
        m_Context->PSSetConstantBuffers(0, 1, &cb);
        m_Context->PSSetShaderResources(0, 1, &smSRV);
        m_Context->PSSetSamplers(0, 1, &smSmp);

        m_Context->RSSetState(m_Wireframe ? m_RasterizerWireframe.Get() : m_RasterizerSolid.Get());
        m_Context->OMSetDepthStencilState(m_DepthStencilState.Get(), 0);

        m_Context->DrawIndexed(mesh.IndexCount, 0, 0);
        ++m_DrawCallsThisFrame;
    }

} // namespace LAEEB
#endif
