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

#include "engine/scene/PrimitiveMesh.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace LAEEB {

    struct DX11GPUMesh {
        Microsoft::WRL::ComPtr<ID3D11Buffer> VertexBuffer;
        Microsoft::WRL::ComPtr<ID3D11Buffer> IndexBuffer;
        uint32_t IndexCount = 0;
    };

    /// 16-byte aligned HLSL Constant Buffer (register b0)
    struct alignas(16) DX11SceneConstants {
        glm::mat4 ViewProj{ 1.0f };
        glm::mat4 Model{ 1.0f };
        glm::mat4 LightViewProj{ 1.0f };
        glm::vec4 Color{ 1.0f, 1.0f, 1.0f, 1.0f };
        glm::vec4 LightDirAndIntensity{ -0.45f, -0.82f, -0.35f, 2.0f };
        glm::vec4 CameraPosAndRoughness{ 0.0f, 2.0f, 6.0f, 0.5f };
        glm::vec4 ArtisticParams{ 1.0f, 0.0f, 0.05f, 0.0f }; // x=DensityScale, y=StyleMode, z=Metallic, w=Emissive
        glm::vec4 PointLightPosRadius{ 0.0f, 1.2f, 0.0f, 9.0f };
        glm::vec4 PointLightColorInt{ 1.0f, 0.50f, 0.14f, 2.2f };
    };

    /// DirectX 11 Scene Renderer with native HLSL compilation & live hot-reload.
    class DX11SceneRenderer {
    public:
        DX11SceneRenderer(ID3D11Device* device, ID3D11DeviceContext* context);
        ~DX11SceneRenderer() = default;

        DX11SceneRenderer(const DX11SceneRenderer&) = delete;
        DX11SceneRenderer& operator=(const DX11SceneRenderer&) = delete;

        void RegisterMesh(const std::string& name, const MeshData& data);

        /// Compile & hot-reload HLSL source (VSMain / PSMain). Keeps last valid shaders on failure.
        bool RecreatePipelineFromHLSL(const std::string& hlslSource, std::string* outErrorLog = nullptr);

        /// Load compiled DXBC blobs directly (e.g. from ShaderCompiler)
        bool RecreatePipelineFromBytecode(const std::vector<uint8_t>& vsBytecode,
                                          const std::vector<uint8_t>& psBytecode,
                                          std::string* outErrorLog = nullptr);

        void SetArtisticParameters(float densityScale, float lightIntensity, float roughness) {
            m_DensityScale   = densityScale;
            m_LightIntensity = lightIntensity;
            m_Roughness      = roughness;
        }

        void SetStyleMode(int styleMode, float outlineWidth = 0.0f) {
            m_StyleMode    = styleMode;
            m_OutlineWidth = outlineWidth;
        }

        void SetDirectionalLight(const glm::vec3& direction, float intensity) {
            m_LightDir       = direction;
            m_LightIntensity = intensity;
        }

        void SetPointLight(const glm::vec3& pos, float radius, const glm::vec3& color, float intensity) {
            m_PointLightPosRadius = glm::vec4(pos, radius);
            m_PointLightColorInt  = glm::vec4(color, intensity);
        }

        bool HasMesh(const std::string& name) const { return m_Meshes.find(name) != m_Meshes.end(); }

        void SetCameraPosition(const glm::vec3& pos) { m_CameraPos = pos; }
        void SetWireframe(bool wireframe)            { m_Wireframe = wireframe; }
        bool IsWireframe() const                     { return m_Wireframe; }

        // Real-time 2048x2048 directional shadow map pass
        void BeginShadowPass();
        void DrawShadow(const std::string& meshName, const glm::mat4& model);
        void EndShadowPass();

        // Fullscreen atmospheric sky gradient + sun disc
        void DrawSky(const glm::mat4& viewProj);

        void Draw(const std::string& meshName,
                  const glm::mat4& model,
                  const glm::vec4& color,
                  const glm::mat4& viewProj,
                  float elapsedTime = 0.0f,
                  float metallic = 0.08f,
                  float roughnessOverride = -1.0f,
                  float emissive = 0.0f);

        uint32_t GetDrawCallCount() const { return m_DrawCallsThisFrame; }
        void ResetFrameStats() { m_DrawCallsThisFrame = 0; }

    private:
        void CreateStatesAndConstantBuffer();
        void LoadDefaultShader();

        ID3D11Device*        m_Device  = nullptr;
        ID3D11DeviceContext* m_Context = nullptr;

        Microsoft::WRL::ComPtr<ID3D11VertexShader>      m_VertexShader;
        Microsoft::WRL::ComPtr<ID3D11PixelShader>       m_PixelShader;
        Microsoft::WRL::ComPtr<ID3D11InputLayout>       m_InputLayout;
        Microsoft::WRL::ComPtr<ID3D11Buffer>            m_ConstantBuffer;
        Microsoft::WRL::ComPtr<ID3D11RasterizerState>   m_RasterizerSolid;
        Microsoft::WRL::ComPtr<ID3D11RasterizerState>   m_RasterizerWireframe;
        Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_DepthStencilState;

        // 2048x2048 Directional Shadow Map resources
        Microsoft::WRL::ComPtr<ID3D11Texture2D>          m_ShadowTex;
        Microsoft::WRL::ComPtr<ID3D11DepthStencilView>   m_ShadowDSV;
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_ShadowSRV;
        Microsoft::WRL::ComPtr<ID3D11SamplerState>       m_ShadowSampler;
        glm::mat4 m_LightViewProj{ 1.0f };

        // Atmospheric Sky pipeline
        Microsoft::WRL::ComPtr<ID3D11VertexShader>      m_SkyVS;
        Microsoft::WRL::ComPtr<ID3D11PixelShader>       m_SkyPS;
        Microsoft::WRL::ComPtr<ID3D11Buffer>            m_SkyCB;
        Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_SkyDepthState;

        std::unordered_map<std::string, DX11GPUMesh> m_Meshes;

        glm::vec3 m_LightDir       { -0.45f, -0.82f, -0.35f };
        glm::vec3 m_CameraPos      { 0.0f, 2.0f, 6.0f };
        glm::vec4 m_PointLightPosRadius { 0.0f, 1.2f, 0.0f, 9.0f };
        glm::vec4 m_PointLightColorInt  { 1.0f, 0.50f, 0.14f, 2.2f };
        float     m_DensityScale   = 1.0f;
        float     m_LightIntensity = 2.0f;
        float     m_Roughness      = 0.5f;
        int       m_StyleMode      = 0;
        float     m_OutlineWidth   = 0.0f;
        bool      m_Wireframe      = false;
        uint32_t  m_DrawCallsThisFrame = 0;
    };

} // namespace LAEEB
#endif
