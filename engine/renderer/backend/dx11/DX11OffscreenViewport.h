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
#include <cstdint>

namespace LAEEB {

    class DX11OffscreenViewport {
    public:
        explicit DX11OffscreenViewport(ID3D11Device* device);
        ~DX11OffscreenViewport() = default;

        DX11OffscreenViewport(const DX11OffscreenViewport&) = delete;
        DX11OffscreenViewport& operator=(const DX11OffscreenViewport&) = delete;

        void Resize(uint32_t width, uint32_t height);
        void BindAndClear(ID3D11DeviceContext* ctx,
                          float r = 0.08f, float g = 0.09f, float b = 0.12f, float a = 1.0f);

        bool IsValid() const { return m_ColorSRV != nullptr && m_ColorRTV != nullptr && m_DepthDSV != nullptr; }
        uint32_t GetWidth()  const { return m_Width; }
        uint32_t GetHeight() const { return m_Height; }

        ID3D11ShaderResourceView* GetShaderResourceView() const { return m_ColorSRV.Get(); }
        void* GetImGuiTextureID() const { return static_cast<void*>(m_ColorSRV.Get()); }

    private:
        void Release();

        ID3D11Device* m_Device = nullptr;

        Microsoft::WRL::ComPtr<ID3D11Texture2D>          m_ColorTexture;
        Microsoft::WRL::ComPtr<ID3D11RenderTargetView>   m_ColorRTV;
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_ColorSRV;

        Microsoft::WRL::ComPtr<ID3D11Texture2D>          m_DepthTexture;
        Microsoft::WRL::ComPtr<ID3D11DepthStencilView>   m_DepthDSV;

        uint32_t m_Width  = 0;
        uint32_t m_Height = 0;
    };

} // namespace LAEEB
#endif
