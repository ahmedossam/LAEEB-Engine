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
#include <string>

namespace LAEEB {

    struct PyroSimSettings {
        float     Buoyancy         = 2.6f;
        float     Vorticity        = 3.2f;
        float     Dissipation      = 0.35f;
        float     CoolingRate      = 0.85f;
        float     BurnRate         = 1.4f;
        float     AmbientTemp      = 0.0f;
        int       JacobiIterations = 16;
        glm::vec3 Wind             { 0.0f, 0.0f, 0.0f };
    };

    struct PyroRenderSettings {
        glm::vec3 BoxMin           { -2.0f, 0.0f, -2.0f };
        glm::vec3 BoxMax           {  2.0f, 4.0f,  2.0f };
        float     DensityScale     = 1.5f;
        float     TemperatureScale = 1.2f;
        float     AbsorptionCoeff  = 1.4f;
        float     ScatteringCoeff  = 1.1f;
        float     HGAnisotropy     = 0.45f;
        int       StyleMode        = 0; // 0=Realistic, 1=Cel, 2=Pixel, 3=Ink
    };

    /// Full GPU 3D Pyro Fluid Solver & Volumetric Raymarcher (DirectX 11 + HLSL SM 5.0).
    class DX11PyroRenderer {
    public:
        DX11PyroRenderer(ID3D11Device* device, ID3D11DeviceContext* context, uint32_t resolution = 64);
        ~DX11PyroRenderer() = default;

        DX11PyroRenderer(const DX11PyroRenderer&) = delete;
        DX11PyroRenderer& operator=(const DX11PyroRenderer&) = delete;

        bool IsReady() const { return m_IsReady; }
        uint32_t GetResolution() const { return m_Resolution; }
        void SetResolution(uint32_t resolution);

        PyroSimSettings& GetSimSettings() { return m_SimSettings; }
        const PyroSimSettings& GetSimSettings() const { return m_SimSettings; }

        void Reset();
        void Inject(const glm::vec3& normPos, float radius,
                    float density, float temperature, float fuel,
                    const glm::vec3& velocity, float turbulence = 0.35f);
        void Step(float dt);

        void Render(const glm::mat4& viewProj,
                    const glm::vec3& cameraPos,
                    const glm::vec3& lightDir,
                    float lightIntensity,
                    const PyroRenderSettings& settings);

    private:
        struct VolumeTexture3D {
            Microsoft::WRL::ComPtr<ID3D11Texture3D>           Texture;
            Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>  SRV;
            Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> UAV;
        };

        bool CreateVolumeTextures(uint32_t res);
        bool CreateVolumeTex(uint32_t w, uint32_t h, uint32_t d, DXGI_FORMAT fmt, VolumeTexture3D& out);
        bool CompileShaders();
        void CreateStatesAndGeometry();
        void UpdateSimCB(float dt,
                         const glm::vec3& emitPos = { 0.5f, 0.15f, 0.5f },
                         float emitRad = 0.1f,
                         float emitDen = 0.0f,
                         float emitTemp = 0.0f,
                         float emitFuel = 0.0f,
                         const glm::vec3& emitVel = { 0.0f, 0.0f, 0.0f },
                         float turbulence = 0.35f);
        void ClearCSBindings();
        void DispatchGrid(uint32_t groupSize = 8);

        ID3D11Device*        m_Device  = nullptr;
        ID3D11DeviceContext* m_Context = nullptr;

        uint32_t m_Resolution  = 64;
        float    m_ElapsedTime = 0.0f;
        bool     m_IsReady     = false;

        PyroSimSettings m_SimSettings;

        // Ping-pong 3D fluid grids
        VolumeTexture3D m_Vel[2];
        VolumeTexture3D m_DTF[2]; // R=Density, G=Temperature, B=Fuel
        VolumeTexture3D m_Curl;
        VolumeTexture3D m_Divergence;
        VolumeTexture3D m_Pressure[2];
        VolumeTexture3D m_Occupancy; // (res/4)^3 coarse occupancy
        int m_CurrVel = 0;
        int m_CurrDTF = 0;

        // Compute shaders
        Microsoft::WRL::ComPtr<ID3D11ComputeShader> m_CSInject;
        Microsoft::WRL::ComPtr<ID3D11ComputeShader> m_CSBuoyancy;
        Microsoft::WRL::ComPtr<ID3D11ComputeShader> m_CSDeclCurl;
        Microsoft::WRL::ComPtr<ID3D11ComputeShader> m_CSVorticity;
        Microsoft::WRL::ComPtr<ID3D11ComputeShader> m_CSDivergence;
        Microsoft::WRL::ComPtr<ID3D11ComputeShader> m_CSJacobi;
        Microsoft::WRL::ComPtr<ID3D11ComputeShader> m_CSProject;
        Microsoft::WRL::ComPtr<ID3D11ComputeShader> m_CSAdvect;
        Microsoft::WRL::ComPtr<ID3D11ComputeShader> m_CSOccupancy;

        // Raymarching graphics pipeline
        Microsoft::WRL::ComPtr<ID3D11VertexShader>      m_RayVS;
        Microsoft::WRL::ComPtr<ID3D11PixelShader>       m_RayPS;
        Microsoft::WRL::ComPtr<ID3D11InputLayout>       m_RayInputLayout;
        Microsoft::WRL::ComPtr<ID3D11Buffer>            m_SimCB;
        Microsoft::WRL::ComPtr<ID3D11Buffer>            m_RayCB;
        Microsoft::WRL::ComPtr<ID3D11Buffer>            m_CubeVB;
        Microsoft::WRL::ComPtr<ID3D11Buffer>            m_CubeIB;
        uint32_t                                        m_CubeIndexCount = 0;

        Microsoft::WRL::ComPtr<ID3D11SamplerState>      m_LinearClamp;
        Microsoft::WRL::ComPtr<ID3D11SamplerState>      m_PointClamp;
        Microsoft::WRL::ComPtr<ID3D11RasterizerState>   m_CullFrontRS;
        Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_DepthReadOnlyDS;
        Microsoft::WRL::ComPtr<ID3D11BlendState>        m_AlphaBlendState;
    };

} // namespace LAEEB
#endif
