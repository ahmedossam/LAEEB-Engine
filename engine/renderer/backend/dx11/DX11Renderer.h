#pragma once

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>

#include <cstdint>
#include <string>

namespace LAEEB {

    class DX11Renderer {
    public:
        DX11Renderer(HWND hwnd, uint32_t width, uint32_t height);
        ~DX11Renderer();

        DX11Renderer(const DX11Renderer&) = delete;
        DX11Renderer& operator=(const DX11Renderer&) = delete;

        void BeginFrame(float r = 0.06f, float g = 0.07f, float b = 0.09f, float a = 1.0f);
        void BindBackBuffer();
        void EndFrame(bool vsync = true);
        void Resize(uint32_t width, uint32_t height);

        ID3D11Device*        GetDevice()        const { return m_Device.Get(); }
        ID3D11DeviceContext* GetDeviceContext() const { return m_Context.Get(); }
        IDXGISwapChain*      GetSwapChain()     const { return m_SwapChain.Get(); }
        uint32_t             GetWidth()         const { return m_Width; }
        uint32_t             GetHeight()        const { return m_Height; }
        const std::string&   GetAdapterName()   const { return m_AdapterName; }

    private:
        void CreateRenderTarget();
        void CleanupRenderTarget();

        Microsoft::WRL::ComPtr<ID3D11Device>           m_Device;
        Microsoft::WRL::ComPtr<ID3D11DeviceContext>    m_Context;
        Microsoft::WRL::ComPtr<IDXGISwapChain>         m_SwapChain;
        Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_BackBufferRTV;

        uint32_t    m_Width = 1280;
        uint32_t    m_Height = 720;
        std::string m_AdapterName = "Unknown DX11 GPU";
    };

} // namespace LAEEB
#endif
