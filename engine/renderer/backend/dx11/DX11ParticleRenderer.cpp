#include "DX11ParticleRenderer.h"

#ifdef _WIN32
#include "engine/core/Log.h"
#include "engine/shader/ShaderCompiler.h"

#include <cmath>
#include <cstring>
#include <fstream>
#include <sstream>

namespace LAEEB {

    namespace {
        struct alignas(16) ParticleCBData {
            glm::mat4 ViewProj;
            glm::vec4 CameraRight;
            glm::vec4 CameraUp;
        };
    }

    DX11ParticleRenderer::DX11ParticleRenderer(ID3D11Device* device, ID3D11DeviceContext* context, uint32_t maxParticles)
        : m_Device(device), m_Context(context), m_MaxParticles(maxParticles)
    {
        if (!m_Device || !m_Context) return;

        std::ifstream in("assets/shaders/particles/particles_dx11.hlsl");
        if (!in.is_open()) {
            LAEEB_LOG_WARN("DX11ParticleRenderer: Could not open particles_dx11.hlsl");
            return;
        }
        std::stringstream ss;
        ss << in.rdbuf();
        std::string src = ss.str();

        auto vsRes = ShaderCompiler::CompileHLSL(src, ShaderStage::Vertex,   "VSMain", "particles_dx11.hlsl");
        auto psRes = ShaderCompiler::CompileHLSL(src, ShaderStage::Fragment, "PSMain", "particles_dx11.hlsl");
        if (!vsRes.Success || !psRes.Success) {
            LAEEB_LOG_ERROR("DX11ParticleRenderer shader compile error: ", vsRes.ErrorLog, psRes.ErrorLog);
            return;
        }

        if (FAILED(m_Device->CreateVertexShader(vsRes.Dxil.data(), vsRes.Dxil.size(), nullptr, m_VS.GetAddressOf()))) return;
        if (FAILED(m_Device->CreatePixelShader(psRes.Dxil.data(), psRes.Dxil.size(), nullptr, m_PS.GetAddressOf()))) return;

        // Constant buffer
        D3D11_BUFFER_DESC cbDesc{};
        cbDesc.ByteWidth      = sizeof(ParticleCBData);
        cbDesc.Usage          = D3D11_USAGE_DYNAMIC;
        cbDesc.BindFlags      = D3D11_BIND_CONSTANT_BUFFER;
        cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        m_Device->CreateBuffer(&cbDesc, nullptr, m_ConstantBuffer.GetAddressOf());

        // Dynamic StructuredBuffer for particle instances
        D3D11_BUFFER_DESC sbDesc{};
        sbDesc.ByteWidth           = m_MaxParticles * sizeof(GpuParticleInstance);
        sbDesc.Usage               = D3D11_USAGE_DYNAMIC;
        sbDesc.BindFlags           = D3D11_BIND_SHADER_RESOURCE;
        sbDesc.CPUAccessFlags      = D3D11_CPU_ACCESS_WRITE;
        sbDesc.MiscFlags           = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
        sbDesc.StructureByteStride = sizeof(GpuParticleInstance);
        if (FAILED(m_Device->CreateBuffer(&sbDesc, nullptr, m_InstanceBuffer.GetAddressOf()))) return;

        D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
        srvDesc.Format               = DXGI_FORMAT_UNKNOWN;
        srvDesc.ViewDimension        = D3D11_SRV_DIMENSION_BUFFER;
        srvDesc.Buffer.FirstElement  = 0;
        srvDesc.Buffer.NumElements   = m_MaxParticles;
        if (FAILED(m_Device->CreateShaderResourceView(m_InstanceBuffer.Get(), &srvDesc, m_InstanceSRV.GetAddressOf()))) return;

        // Additive glow blend state
        D3D11_BLEND_DESC bd{};
        bd.RenderTarget[0].BlendEnable           = TRUE;
        bd.RenderTarget[0].SrcBlend              = D3D11_BLEND_SRC_ALPHA;
        bd.RenderTarget[0].DestBlend             = D3D11_BLEND_ONE;
        bd.RenderTarget[0].BlendOp               = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].SrcBlendAlpha         = D3D11_BLEND_ONE;
        bd.RenderTarget[0].DestBlendAlpha        = D3D11_BLEND_ONE;
        bd.RenderTarget[0].BlendOpAlpha          = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        m_Device->CreateBlendState(&bd, m_AdditiveBlend.GetAddressOf());

        D3D11_DEPTH_STENCIL_DESC ds{};
        ds.DepthEnable    = TRUE;
        ds.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        ds.DepthFunc      = D3D11_COMPARISON_LESS_EQUAL;
        m_Device->CreateDepthStencilState(&ds, m_DepthReadOnly.GetAddressOf());

        D3D11_RASTERIZER_DESC rs{};
        rs.FillMode = D3D11_FILL_SOLID;
        rs.CullMode = D3D11_CULL_NONE;
        m_Device->CreateRasterizerState(&rs, m_NoCullRS.GetAddressOf());

        m_Particles.resize(m_MaxParticles);
        m_GpuScratch.resize(m_MaxParticles);
        for (auto& p : m_Particles) {
            Respawn(p, true);
        }

        m_IsReady = true;
        LAEEB_LOG_INFO("DX11ParticleRenderer initialized (", m_MaxParticles, " glowing GPU ember billboards).");
    }

    void DX11ParticleRenderer::Respawn(CpuParticle& p, bool randomAge) {
        auto nextRand = [&]() -> float {
            m_RngState ^= m_RngState << 13;
            m_RngState ^= m_RngState >> 17;
            m_RngState ^= m_RngState << 5;
            return static_cast<float>(m_RngState & 0xFFFFu) / 65535.0f;
        };

        float angle = nextRand() * 6.2831853f;
        float rad   = std::sqrt(nextRand()) * 0.55f;
        p.Position  = m_EmitterOrigin + glm::vec3(std::cos(angle) * rad, nextRand() * 0.35f, std::sin(angle) * rad);
        p.Velocity  = { (nextRand() - 0.5f) * 1.1f, 1.4f + nextRand() * 2.2f, (nextRand() - 0.5f) * 1.1f };
        p.MaxLife   = 0.9f + nextRand() * 1.6f;
        p.Age       = randomAge ? (nextRand() * p.MaxLife) : 0.0f;
        p.Size      = 0.6f + nextRand() * 1.1f;
    }

    void DX11ParticleRenderer::Update(float dt, const glm::vec3& wind) {
        if (!m_IsReady) return;
        dt = (dt > 0.033f) ? 0.033f : dt;
        m_Time += dt;

        for (uint32_t i = 0; i < m_MaxParticles; ++i) {
            auto& p = m_Particles[i];
            p.Age += dt;
            if (p.Age >= p.MaxLife) {
                Respawn(p, false);
            }

            // Swirling thermal turbulence + wind
            float swirlX = std::sin(p.Position.y * 3.2f + m_Time * 4.0f + static_cast<float>(i)) * 1.4f;
            float swirlZ = std::cos(p.Position.y * 2.7f - m_Time * 3.5f + static_cast<float>(i)) * 1.4f;
            p.Velocity.x += (swirlX + wind.x) * dt;
            p.Velocity.z += (swirlZ + wind.z) * dt;
            p.Velocity.y += (0.4f + wind.y) * dt;
            p.Velocity   *= std::exp(-0.55f * dt);
            p.Position   += p.Velocity * dt;

            m_GpuScratch[i].Position = p.Position;
            m_GpuScratch[i].LifeFrac = p.Age / p.MaxLife;
            m_GpuScratch[i].Size     = p.Size;
        }
    }

    void DX11ParticleRenderer::Render(const glm::mat4& viewProj, const glm::mat4& viewMatrix) {
        if (!m_IsReady) return;

        // Upload instance buffer
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (SUCCEEDED(m_Context->Map(m_InstanceBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
            std::memcpy(mapped.pData, m_GpuScratch.data(), m_MaxParticles * sizeof(GpuParticleInstance));
            m_Context->Unmap(m_InstanceBuffer.Get(), 0);
        }

        // Camera basis vectors from view matrix rows
        glm::vec3 camRight{ viewMatrix[0][0], viewMatrix[1][0], viewMatrix[2][0] };
        glm::vec3 camUp   { viewMatrix[0][1], viewMatrix[1][1], viewMatrix[2][1] };

        if (SUCCEEDED(m_Context->Map(m_ConstantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
            ParticleCBData cb{};
            cb.ViewProj    = viewProj;
            cb.CameraRight = glm::vec4(camRight, 0.055f);
            cb.CameraUp    = glm::vec4(camUp, m_Time);
            std::memcpy(mapped.pData, &cb, sizeof(cb));
            m_Context->Unmap(m_ConstantBuffer.Get(), 0);
        }

        ID3D11Buffer* cb = m_ConstantBuffer.Get();
        ID3D11ShaderResourceView* srv = m_InstanceSRV.Get();

        m_Context->IASetInputLayout(nullptr);
        m_Context->IASetVertexBuffers(0, 0, nullptr, nullptr, nullptr);
        m_Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        m_Context->VSSetShader(m_VS.Get(), nullptr, 0);
        m_Context->VSSetConstantBuffers(0, 1, &cb);
        m_Context->VSSetShaderResources(0, 1, &srv);
        m_Context->PSSetShader(m_PS.Get(), nullptr, 0);

        m_Context->RSSetState(m_NoCullRS.Get());
        m_Context->OMSetDepthStencilState(m_DepthReadOnly.Get(), 0);
        const float blendFactor[4] = { 0, 0, 0, 0 };
        m_Context->OMSetBlendState(m_AdditiveBlend.Get(), blendFactor, 0xFFFFFFFF);

        m_Context->DrawInstanced(6, m_MaxParticles, 0, 0);

        // Clean up bindings
        m_Context->OMSetBlendState(nullptr, blendFactor, 0xFFFFFFFF);
        ID3D11ShaderResourceView* nullSRV = nullptr;
        m_Context->VSSetShaderResources(0, 1, &nullSRV);
    }

} // namespace LAEEB
#endif
