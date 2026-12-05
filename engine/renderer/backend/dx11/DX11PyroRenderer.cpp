#include "DX11PyroRenderer.h"

#ifdef _WIN32
#include "engine/core/Log.h"
#include "engine/scene/PrimitiveMesh.h"
#include "engine/shader/ShaderCompiler.h"

#include <fstream>
#include <sstream>
#include <cstring>
#include <algorithm>

namespace LAEEB {

    namespace {
        struct alignas(16) PyroSimCBData {
            uint32_t  GridSize[4];
            glm::vec4 EmitterPosRad;
            glm::vec4 EmitterProps;
            glm::vec4 EmitterVelocity;
            glm::vec4 WindForce;
            glm::vec4 SimParams;
            glm::vec4 ExtraParams;
        };

        struct alignas(16) PyroRayCBData {
            glm::mat4 ViewProj;
            glm::mat4 Model;
            glm::vec4 BoxMin;
            glm::vec4 BoxMax;
            glm::vec4 CameraPos;
            glm::vec4 LightDirAndInt;
            glm::vec4 VolumeParams;
        };

        std::string ReadTextFile(const std::string& path) {
            std::ifstream in(path);
            if (!in.is_open()) return {};
            std::stringstream ss;
            ss << in.rdbuf();
            return ss.str();
        }
    }

    DX11PyroRenderer::DX11PyroRenderer(ID3D11Device* device, ID3D11DeviceContext* context, uint32_t resolution)
        : m_Device(device), m_Context(context), m_Resolution(resolution)
    {
        if (!m_Device || !m_Context) return;

        CreateStatesAndGeometry();
        if (!CompileShaders()) {
            LAEEB_LOG_ERROR("DX11PyroRenderer: Failed to compile HLSL shaders.");
            return;
        }
        if (!CreateVolumeTextures(m_Resolution)) {
            LAEEB_LOG_ERROR("DX11PyroRenderer: Failed to create 3D volume textures.");
            return;
        }

        m_IsReady = true;
        Reset();
        // Inject a welcoming initial fire/smoke plume so the volume is immediately visible
        Inject({ 0.5f, 0.16f, 0.5f }, 0.13f, 2.4f, 3.0f, 1.8f, { 0.0f, 3.2f, 0.0f }, 0.35f);
        LAEEB_LOG_INFO("DX11PyroRenderer: GPU 3D Pyro Compute + Raymarch ready (", m_Resolution, "^3 grid).");
    }

    bool DX11PyroRenderer::CreateVolumeTex(uint32_t w, uint32_t h, uint32_t d, DXGI_FORMAT fmt, VolumeTexture3D& out) {
        out = {};
        D3D11_TEXTURE3D_DESC desc{};
        desc.Width     = w;
        desc.Height    = h;
        desc.Depth     = d;
        desc.MipLevels = 1;
        desc.Format    = fmt;
        desc.Usage     = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;

        if (FAILED(m_Device->CreateTexture3D(&desc, nullptr, out.Texture.GetAddressOf()))) return false;
        if (FAILED(m_Device->CreateShaderResourceView(out.Texture.Get(), nullptr, out.SRV.GetAddressOf()))) return false;
        if (FAILED(m_Device->CreateUnorderedAccessView(out.Texture.Get(), nullptr, out.UAV.GetAddressOf()))) return false;
        return true;
    }

    bool DX11PyroRenderer::CreateVolumeTextures(uint32_t res) {
        m_Resolution = std::clamp(res, 32u, 128u);
        uint32_t occ = std::max(1u, m_Resolution / 4u);

        bool ok = true;
        ok &= CreateVolumeTex(m_Resolution, m_Resolution, m_Resolution, DXGI_FORMAT_R16G16B16A16_FLOAT, m_Vel[0]);
        ok &= CreateVolumeTex(m_Resolution, m_Resolution, m_Resolution, DXGI_FORMAT_R16G16B16A16_FLOAT, m_Vel[1]);
        ok &= CreateVolumeTex(m_Resolution, m_Resolution, m_Resolution, DXGI_FORMAT_R16G16B16A16_FLOAT, m_DTF[0]);
        ok &= CreateVolumeTex(m_Resolution, m_Resolution, m_Resolution, DXGI_FORMAT_R16G16B16A16_FLOAT, m_DTF[1]);
        ok &= CreateVolumeTex(m_Resolution, m_Resolution, m_Resolution, DXGI_FORMAT_R16G16B16A16_FLOAT, m_Curl);
        ok &= CreateVolumeTex(m_Resolution, m_Resolution, m_Resolution, DXGI_FORMAT_R16_FLOAT,          m_Divergence);
        ok &= CreateVolumeTex(m_Resolution, m_Resolution, m_Resolution, DXGI_FORMAT_R16_FLOAT,          m_Pressure[0]);
        ok &= CreateVolumeTex(m_Resolution, m_Resolution, m_Resolution, DXGI_FORMAT_R16_FLOAT,          m_Pressure[1]);
        ok &= CreateVolumeTex(occ,          occ,          occ,          DXGI_FORMAT_R8_UNORM,           m_Occupancy);
        m_CurrVel = 0;
        m_CurrDTF = 0;
        return ok;
    }

    void DX11PyroRenderer::SetResolution(uint32_t resolution) {
        if (resolution == m_Resolution) return;
        if (CreateVolumeTextures(resolution)) {
            Reset();
            LAEEB_LOG_INFO("DX11PyroRenderer: Resized GPU fluid grid to ", m_Resolution, "^3.");
        }
    }

    bool DX11PyroRenderer::CompileShaders() {
        std::string simSrc = ReadTextFile("assets/shaders/pyro/pyro_sim.hlsl");
        std::string raySrc = ReadTextFile("assets/shaders/pyro/pyro_raymarch.hlsl");
        if (simSrc.empty() || raySrc.empty()) {
            LAEEB_LOG_ERROR("DX11PyroRenderer: Could not read pyro_sim.hlsl or pyro_raymarch.hlsl.");
            return false;
        }

        auto compileCS = [&](const char* entry, Microsoft::WRL::ComPtr<ID3D11ComputeShader>& outCS) -> bool {
            auto res = ShaderCompiler::CompileHLSL(simSrc, ShaderStage::Compute, entry, "pyro_sim.hlsl");
            if (!res.Success) {
                LAEEB_LOG_ERROR("DX11PyroRenderer CS [", entry, "] failed: ", res.ErrorLog);
                return false;
            }
            return SUCCEEDED(m_Device->CreateComputeShader(res.Dxil.data(), res.Dxil.size(), nullptr, outCS.GetAddressOf()));
        };

        bool ok = true;
        ok &= compileCS("CSInject",               m_CSInject);
        ok &= compileCS("CSBuoyancyCombustion",   m_CSBuoyancy);
        ok &= compileCS("CSVorticityCurl",        m_CSDeclCurl);
        ok &= compileCS("CSVorticityConfinement", m_CSVorticity);
        ok &= compileCS("CSDivergence",           m_CSDivergence);
        ok &= compileCS("CSJacobiPressure",       m_CSJacobi);
        ok &= compileCS("CSProjectVelocity",      m_CSProject);
        ok &= compileCS("CSAdvect",               m_CSAdvect);
        ok &= compileCS("CSBuildOccupancy",       m_CSOccupancy);
        if (!ok) return false;

        auto vsRes = ShaderCompiler::CompileHLSL(raySrc, ShaderStage::Vertex, "VSMain", "pyro_raymarch.hlsl");
        if (!vsRes.Success) {
            LAEEB_LOG_ERROR("DX11PyroRenderer VS failed: ", vsRes.ErrorLog);
            return false;
        }
        auto psRes = ShaderCompiler::CompileHLSL(raySrc, ShaderStage::Fragment, "PSMain", "pyro_raymarch.hlsl");
        if (!psRes.Success) {
            LAEEB_LOG_ERROR("DX11PyroRenderer PS failed: ", psRes.ErrorLog);
            return false;
        }

        if (FAILED(m_Device->CreateVertexShader(vsRes.Dxil.data(), vsRes.Dxil.size(), nullptr, m_RayVS.GetAddressOf()))) return false;
        if (FAILED(m_Device->CreatePixelShader(psRes.Dxil.data(), psRes.Dxil.size(), nullptr, m_RayPS.GetAddressOf()))) return false;

        const D3D11_INPUT_ELEMENT_DESC layoutDesc[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, Position), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, Normal),   D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, offsetof(Vertex, UV),       D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };
        if (FAILED(m_Device->CreateInputLayout(layoutDesc, 3, vsRes.Dxil.data(), vsRes.Dxil.size(), m_RayInputLayout.GetAddressOf()))) {
            return false;
        }

        return true;
    }

    void DX11PyroRenderer::CreateStatesAndGeometry() {
        // Constant buffers
        D3D11_BUFFER_DESC cbDesc{};
        cbDesc.Usage          = D3D11_USAGE_DYNAMIC;
        cbDesc.BindFlags      = D3D11_BIND_CONSTANT_BUFFER;
        cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

        cbDesc.ByteWidth = sizeof(PyroSimCBData);
        m_Device->CreateBuffer(&cbDesc, nullptr, m_SimCB.GetAddressOf());

        cbDesc.ByteWidth = sizeof(PyroRayCBData);
        m_Device->CreateBuffer(&cbDesc, nullptr, m_RayCB.GetAddressOf());

        // Unit cube geometry for bounding-box raymarching
        MeshData cube = PrimitiveMesh::CreateCube();
        m_CubeIndexCount = static_cast<uint32_t>(cube.Indices.size());

        D3D11_BUFFER_DESC vbDesc{};
        vbDesc.ByteWidth = static_cast<UINT>(cube.Vertices.size() * sizeof(Vertex));
        vbDesc.Usage     = D3D11_USAGE_IMMUTABLE;
        vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        D3D11_SUBRESOURCE_DATA vbData{ cube.Vertices.data(), 0, 0 };
        m_Device->CreateBuffer(&vbDesc, &vbData, m_CubeVB.GetAddressOf());

        D3D11_BUFFER_DESC ibDesc{};
        ibDesc.ByteWidth = static_cast<UINT>(cube.Indices.size() * sizeof(uint32_t));
        ibDesc.Usage     = D3D11_USAGE_IMMUTABLE;
        ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
        D3D11_SUBRESOURCE_DATA ibData{ cube.Indices.data(), 0, 0 };
        m_Device->CreateBuffer(&ibDesc, &ibData, m_CubeIB.GetAddressOf());

        // Linear & Point clamp samplers
        D3D11_SAMPLER_DESC samp{};
        samp.Filter   = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        samp.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
        samp.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
        samp.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        m_Device->CreateSamplerState(&samp, m_LinearClamp.GetAddressOf());

        samp.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        m_Device->CreateSamplerState(&samp, m_PointClamp.GetAddressOf());

        // Front-face culling so raymarching still renders when camera is inside the volume
        D3D11_RASTERIZER_DESC rs{};
        rs.FillMode              = D3D11_FILL_SOLID;
        rs.CullMode              = D3D11_CULL_FRONT;
        rs.FrontCounterClockwise = TRUE;
        rs.DepthClipEnable       = FALSE;
        m_Device->CreateRasterizerState(&rs, m_CullFrontRS.GetAddressOf());

        // Depth test enabled (occluded by solid geometry), depth write disabled
        D3D11_DEPTH_STENCIL_DESC ds{};
        ds.DepthEnable    = TRUE;
        ds.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        ds.DepthFunc      = D3D11_COMPARISON_LESS_EQUAL;
        m_Device->CreateDepthStencilState(&ds, m_DepthReadOnlyDS.GetAddressOf());

        // Standard alpha blend over scene color
        D3D11_BLEND_DESC blend{};
        blend.RenderTarget[0].BlendEnable           = TRUE;
        blend.RenderTarget[0].SrcBlend              = D3D11_BLEND_SRC_ALPHA;
        blend.RenderTarget[0].DestBlend             = D3D11_BLEND_INV_SRC_ALPHA;
        blend.RenderTarget[0].BlendOp               = D3D11_BLEND_OP_ADD;
        blend.RenderTarget[0].SrcBlendAlpha         = D3D11_BLEND_ONE;
        blend.RenderTarget[0].DestBlendAlpha        = D3D11_BLEND_INV_SRC_ALPHA;
        blend.RenderTarget[0].BlendOpAlpha          = D3D11_BLEND_OP_ADD;
        blend.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        m_Device->CreateBlendState(&blend, m_AlphaBlendState.GetAddressOf());
    }

    void DX11PyroRenderer::UpdateSimCB(float dt, const glm::vec3& emitPos, float emitRad,
                                       float emitDen, float emitTemp, float emitFuel,
                                       const glm::vec3& emitVel, float turbulence) {
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (SUCCEEDED(m_Context->Map(m_SimCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
            PyroSimCBData cb{};
            cb.GridSize[0]     = m_Resolution;
            cb.GridSize[1]     = m_Resolution;
            cb.GridSize[2]     = m_Resolution;
            cb.GridSize[3]     = 0;
            cb.EmitterPosRad   = glm::vec4(emitPos, emitRad);
            cb.EmitterProps    = glm::vec4(emitDen, emitTemp, emitFuel, 0.0f);
            cb.EmitterVelocity = glm::vec4(emitVel, turbulence);
            cb.WindForce       = glm::vec4(m_SimSettings.Wind, 0.0f);
            cb.SimParams       = glm::vec4(dt, m_SimSettings.Buoyancy, m_SimSettings.Vorticity, m_SimSettings.Dissipation);
            cb.ExtraParams     = glm::vec4(m_SimSettings.CoolingRate, m_SimSettings.BurnRate, m_SimSettings.AmbientTemp, m_ElapsedTime);
            std::memcpy(mapped.pData, &cb, sizeof(cb));
            m_Context->Unmap(m_SimCB.Get(), 0);
        }
        ID3D11Buffer* cb = m_SimCB.Get();
        m_Context->CSSetConstantBuffers(0, 1, &cb);
    }

    void DX11PyroRenderer::ClearCSBindings() {
        ID3D11ShaderResourceView*  nullSRVs[2] = { nullptr, nullptr };
        ID3D11UnorderedAccessView* nullUAVs[2] = { nullptr, nullptr };
        m_Context->CSSetShaderResources(0, 2, nullSRVs);
        m_Context->CSSetUnorderedAccessViews(0, 2, nullUAVs, nullptr);
    }

    void DX11PyroRenderer::DispatchGrid(uint32_t groupSize) {
        uint32_t groups = (m_Resolution + groupSize - 1) / groupSize;
        m_Context->Dispatch(groups, groups, groups);
    }

    void DX11PyroRenderer::Reset() {
        if (!m_IsReady) return;
        const float zero[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        for (int i = 0; i < 2; ++i) {
            m_Context->ClearUnorderedAccessViewFloat(m_Vel[i].UAV.Get(), zero);
            m_Context->ClearUnorderedAccessViewFloat(m_DTF[i].UAV.Get(), zero);
            m_Context->ClearUnorderedAccessViewFloat(m_Pressure[i].UAV.Get(), zero);
        }
        m_Context->ClearUnorderedAccessViewFloat(m_Curl.UAV.Get(), zero);
        m_Context->ClearUnorderedAccessViewFloat(m_Divergence.UAV.Get(), zero);
        m_Context->ClearUnorderedAccessViewFloat(m_Occupancy.UAV.Get(), zero);
        m_ElapsedTime = 0.0f;
    }

    void DX11PyroRenderer::Inject(const glm::vec3& normPos, float radius,
                                  float density, float temperature, float fuel,
                                  const glm::vec3& velocity, float turbulence) {
        if (!m_IsReady) return;
        UpdateSimCB(0.016f, normPos, radius, density, temperature, fuel, velocity, turbulence);

        ID3D11UnorderedAccessView* uavs[2] = { m_Vel[m_CurrVel].UAV.Get(), m_DTF[m_CurrDTF].UAV.Get() };
        m_Context->CSSetShader(m_CSInject.Get(), nullptr, 0);
        m_Context->CSSetUnorderedAccessViews(0, 2, uavs, nullptr);
        DispatchGrid(8);
        ClearCSBindings();

        // Update coarse occupancy immediately so an injected burst is visible even when paused
        ID3D11ShaderResourceView*  dtfSRV = m_DTF[m_CurrDTF].SRV.Get();
        ID3D11UnorderedAccessView* occUAV = m_Occupancy.UAV.Get();
        m_Context->CSSetShader(m_CSOccupancy.Get(), nullptr, 0);
        m_Context->CSSetShaderResources(0, 1, &dtfSRV);
        m_Context->CSSetUnorderedAccessViews(0, 1, &occUAV, nullptr);
        uint32_t occGroups = std::max(1u, ((m_Resolution / 4u) + 3u) / 4u);
        m_Context->Dispatch(occGroups, occGroups, occGroups);
        ClearCSBindings();
    }

    void DX11PyroRenderer::Step(float dt) {
        if (!m_IsReady) return;
        dt = std::clamp(dt, 0.001f, 0.033f);
        m_ElapsedTime += dt;

        UpdateSimCB(dt);
        ID3D11SamplerState* linear = m_LinearClamp.Get();
        m_Context->CSSetSamplers(0, 1, &linear);

        // 1. Buoyancy, Combustion & Cooling
        {
            ID3D11UnorderedAccessView* uavs[2] = { m_Vel[m_CurrVel].UAV.Get(), m_DTF[m_CurrDTF].UAV.Get() };
            m_Context->CSSetShader(m_CSBuoyancy.Get(), nullptr, 0);
            m_Context->CSSetUnorderedAccessViews(0, 2, uavs, nullptr);
            DispatchGrid(8);
            ClearCSBindings();
        }

        // 2. Vorticity Confinement (Curl -> Confinement Force)
        if (m_SimSettings.Vorticity > 0.01f) {
            ID3D11ShaderResourceView*  velSRV  = m_Vel[m_CurrVel].SRV.Get();
            ID3D11UnorderedAccessView* curlUAV = m_Curl.UAV.Get();
            m_Context->CSSetShader(m_CSDeclCurl.Get(), nullptr, 0);
            m_Context->CSSetShaderResources(0, 1, &velSRV);
            m_Context->CSSetUnorderedAccessViews(0, 1, &curlUAV, nullptr);
            DispatchGrid(8);
            ClearCSBindings();

            ID3D11ShaderResourceView*  curlSRV = m_Curl.SRV.Get();
            ID3D11UnorderedAccessView* velUAV  = m_Vel[m_CurrVel].UAV.Get();
            m_Context->CSSetShader(m_CSVorticity.Get(), nullptr, 0);
            m_Context->CSSetShaderResources(0, 1, &curlSRV);
            m_Context->CSSetUnorderedAccessViews(0, 1, &velUAV, nullptr);
            DispatchGrid(8);
            ClearCSBindings();
        }

        // 3. Incompressibility: Divergence -> Jacobi Pressure -> Velocity Projection
        {
            ID3D11ShaderResourceView*  velSRV = m_Vel[m_CurrVel].SRV.Get();
            ID3D11UnorderedAccessView* divUAV = m_Divergence.UAV.Get();
            m_Context->CSSetShader(m_CSDivergence.Get(), nullptr, 0);
            m_Context->CSSetShaderResources(0, 1, &velSRV);
            m_Context->CSSetUnorderedAccessViews(0, 1, &divUAV, nullptr);
            DispatchGrid(8);
            ClearCSBindings();

            const float zero[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
            m_Context->ClearUnorderedAccessViewFloat(m_Pressure[0].UAV.Get(), zero);

            int pSrc = 0;
            int iterations = std::clamp(m_SimSettings.JacobiIterations, 4, 40);
            m_Context->CSSetShader(m_CSJacobi.Get(), nullptr, 0);
            for (int i = 0; i < iterations; ++i) {
                int pDst = 1 - pSrc;
                ID3D11ShaderResourceView*  srvs[2] = { m_Pressure[pSrc].SRV.Get(), m_Divergence.SRV.Get() };
                ID3D11UnorderedAccessView* uav     = m_Pressure[pDst].UAV.Get();
                m_Context->CSSetShaderResources(0, 2, srvs);
                m_Context->CSSetUnorderedAccessViews(0, 1, &uav, nullptr);
                DispatchGrid(8);
                ClearCSBindings();
                pSrc = pDst;
            }

            ID3D11ShaderResourceView*  pressSRV = m_Pressure[pSrc].SRV.Get();
            ID3D11UnorderedAccessView* velUAV   = m_Vel[m_CurrVel].UAV.Get();
            m_Context->CSSetShader(m_CSProject.Get(), nullptr, 0);
            m_Context->CSSetShaderResources(0, 1, &pressSRV);
            m_Context->CSSetUnorderedAccessViews(0, 1, &velUAV, nullptr);
            DispatchGrid(8);
            ClearCSBindings();
        }

        // 4. Trilinear Semi-Lagrangian Advection (Ping-Pong)
        {
            int nextVel = 1 - m_CurrVel;
            int nextDTF = 1 - m_CurrDTF;
            ID3D11ShaderResourceView*  srvs[2] = { m_Vel[m_CurrVel].SRV.Get(), m_DTF[m_CurrDTF].SRV.Get() };
            ID3D11UnorderedAccessView* uavs[2] = { m_Vel[nextVel].UAV.Get(),   m_DTF[nextDTF].UAV.Get() };
            m_Context->CSSetShader(m_CSAdvect.Get(), nullptr, 0);
            m_Context->CSSetShaderResources(0, 2, srvs);
            m_Context->CSSetUnorderedAccessViews(0, 2, uavs, nullptr);
            DispatchGrid(8);
            ClearCSBindings();
            m_CurrVel = nextVel;
            m_CurrDTF = nextDTF;
        }

        // 5. Stage 3: Build Coarse Occupancy Grid for Empty-Space Skipping
        {
            ID3D11ShaderResourceView*  dtfSRV = m_DTF[m_CurrDTF].SRV.Get();
            ID3D11UnorderedAccessView* occUAV = m_Occupancy.UAV.Get();
            m_Context->CSSetShader(m_CSOccupancy.Get(), nullptr, 0);
            m_Context->CSSetShaderResources(0, 1, &dtfSRV);
            m_Context->CSSetUnorderedAccessViews(0, 1, &occUAV, nullptr);
            uint32_t occGroups = std::max(1u, ((m_Resolution / 4u) + 3u) / 4u);
            m_Context->Dispatch(occGroups, occGroups, occGroups);
            ClearCSBindings();
        }

        m_Context->CSSetShader(nullptr, nullptr, 0);
    }

    void DX11PyroRenderer::Render(const glm::mat4& viewProj,
                                  const glm::vec3& cameraPos,
                                  const glm::vec3& lightDir,
                                  float lightIntensity,
                                  const PyroRenderSettings& settings) {
        if (!m_IsReady) return;

        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (SUCCEEDED(m_Context->Map(m_RayCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
            PyroRayCBData cb{};
            cb.ViewProj       = viewProj;
            cb.Model          = glm::mat4(1.0f);
            cb.BoxMin         = glm::vec4(settings.BoxMin, settings.DensityScale);
            cb.BoxMax         = glm::vec4(settings.BoxMax, settings.TemperatureScale);
            cb.CameraPos      = glm::vec4(cameraPos, settings.AbsorptionCoeff);
            cb.LightDirAndInt = glm::vec4(lightDir, lightIntensity);
            cb.VolumeParams   = glm::vec4(settings.ScatteringCoeff, settings.HGAnisotropy,
                                          static_cast<float>(settings.StyleMode), m_ElapsedTime);
            std::memcpy(mapped.pData, &cb, sizeof(cb));
            m_Context->Unmap(m_RayCB.Get(), 0);
        }

        UINT stride = sizeof(Vertex);
        UINT offset = 0;
        ID3D11Buffer* vb = m_CubeVB.Get();
        ID3D11Buffer* cb = m_RayCB.Get();
        ID3D11ShaderResourceView* srvs[2] = { m_DTF[m_CurrDTF].SRV.Get(), m_Occupancy.SRV.Get() };
        ID3D11SamplerState* samps[2]      = { m_LinearClamp.Get(), m_PointClamp.Get() };

        m_Context->IASetInputLayout(m_RayInputLayout.Get());
        m_Context->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
        m_Context->IASetIndexBuffer(m_CubeIB.Get(), DXGI_FORMAT_R32_UINT, 0);
        m_Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        m_Context->VSSetShader(m_RayVS.Get(), nullptr, 0);
        m_Context->VSSetConstantBuffers(0, 1, &cb);
        m_Context->PSSetShader(m_RayPS.Get(), nullptr, 0);
        m_Context->PSSetConstantBuffers(0, 1, &cb);
        m_Context->PSSetShaderResources(0, 2, srvs);
        m_Context->PSSetSamplers(0, 2, samps);

        m_Context->RSSetState(m_CullFrontRS.Get());
        m_Context->OMSetDepthStencilState(m_DepthReadOnlyDS.Get(), 0);
        const float blendFactor[4] = { 0, 0, 0, 0 };
        m_Context->OMSetBlendState(m_AlphaBlendState.Get(), blendFactor, 0xFFFFFFFF);

        m_Context->DrawIndexed(m_CubeIndexCount, 0, 0);

        // Restore blend & SRVs cleanly
        m_Context->OMSetBlendState(nullptr, blendFactor, 0xFFFFFFFF);
        ID3D11ShaderResourceView* nullSRVs[2] = { nullptr, nullptr };
        m_Context->PSSetShaderResources(0, 2, nullSRVs);
    }

} // namespace LAEEB
#endif
