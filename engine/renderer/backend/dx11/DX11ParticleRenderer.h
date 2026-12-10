#pragma once

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <d3d11.h>
#include <wrl/client.h>
#include <glm.hpp>

#include <cstdint>
#include <vector>

namespace LAEEB {

    /// Instanced GPU 3D Particle Renderer (glowing fire embers & sparks with additive blending).
    class DX11ParticleRenderer {
    public:
        DX11ParticleRenderer(ID3D11Device* device, ID3D11DeviceContext* context, uint32_t maxParticles = 512);
        ~DX11ParticleRenderer() = default;

        DX11ParticleRenderer(const DX11ParticleRenderer&) = delete;
        DX11ParticleRenderer& operator=(const DX11ParticleRenderer&) = delete;

        bool IsReady() const { return m_IsReady; }
        void SetEmitterOrigin(const glm::vec3& origin) { m_EmitterOrigin = origin; }

        void Update(float dt, const glm::vec3& wind = { 0.0f, 0.0f, 0.0f });
        void Render(const glm::mat4& viewProj, const glm::mat4& viewMatrix);

    private:
        struct CpuParticle {
            glm::vec3 Position{ 0.0f };
            glm::vec3 Velocity{ 0.0f };
            float     Age     = 0.0f;
            float     MaxLife = 1.5f;
            float     Size    = 1.0f;
        };

        struct alignas(16) GpuParticleInstance {
            glm::vec3 Position{ 0.0f };
            float     LifeFrac = 0.0f;
            float     Size     = 1.0f;
            float     Pad[3]   = { 0, 0, 0 };
        };

        void Respawn(CpuParticle& p, bool randomAge = false);

        ID3D11Device*        m_Device  = nullptr;
        ID3D11DeviceContext* m_Context = nullptr;
        uint32_t             m_MaxParticles = 512;
        bool                 m_IsReady = false;
        float                m_Time    = 0.0f;
        uint32_t             m_RngState = 133791u;
        glm::vec3            m_EmitterOrigin{ 0.0f, 0.35f, 0.0f };

        std::vector<CpuParticle>         m_Particles;
        std::vector<GpuParticleInstance> m_GpuScratch;

        Microsoft::WRL::ComPtr<ID3D11VertexShader>       m_VS;
        Microsoft::WRL::ComPtr<ID3D11PixelShader>        m_PS;
        Microsoft::WRL::ComPtr<ID3D11Buffer>             m_ConstantBuffer;
        Microsoft::WRL::ComPtr<ID3D11Buffer>             m_InstanceBuffer;
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_InstanceSRV;
        Microsoft::WRL::ComPtr<ID3D11BlendState>         m_AdditiveBlend;
        Microsoft::WRL::ComPtr<ID3D11DepthStencilState>  m_DepthReadOnly;
        Microsoft::WRL::ComPtr<ID3D11RasterizerState>    m_NoCullRS;
    };

} // namespace LAEEB
#endif
