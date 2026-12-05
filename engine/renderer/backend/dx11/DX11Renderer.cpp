#include "DX11Renderer.h"

#ifdef _WIN32
#include "engine/core/Log.h"
#include <stdexcept>

namespace LAEEB {

    DX11Renderer::DX11Renderer(HWND hwnd, uint32_t width, uint32_t height)
        : m_Width(width > 0 ? width : 1280), m_Height(height > 0 ? height : 720)
    {
        DXGI_SWAP_CHAIN_DESC sd{};
        sd.BufferCount                        = 2;
        sd.BufferDesc.Width                   = m_Width;
        sd.BufferDesc.Height                  = m_Height;
        sd.BufferDesc.Format                  = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferDesc.RefreshRate.Numerator   = 60;
        sd.BufferDesc.RefreshRate.Denominator = 1;
        sd.Flags                              = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
        sd.BufferUsage                        = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow                       = hwnd;
        sd.SampleDesc.Count                   = 1;
        sd.SampleDesc.Quality                 = 0;
        sd.Windowed                           = TRUE;
        sd.SwapEffect                         = DXGI_SWAP_EFFECT_DISCARD;

        UINT createDeviceFlags = 0;
#ifdef _DEBUG
        createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

        D3D_FEATURE_LEVEL featureLevel{};
        const D3D_FEATURE_LEVEL featureLevels[] = {
            D3D_FEATURE_LEVEL_11_1,
            D3D_FEATURE_LEVEL_11_0,
            D3D_FEATURE_LEVEL_10_0
        };

        HRESULT hr = D3D11CreateDeviceAndSwapChain(
            nullptr,
            D3D_DRIVER_TYPE_HARDWARE,
            nullptr,
            createDeviceFlags,
            featureLevels,
            static_cast<UINT>(sizeof(featureLevels) / sizeof(featureLevels[0])),
            D3D11_SDK_VERSION,
            &sd,
            m_SwapChain.GetAddressOf(),
            m_Device.GetAddressOf(),
            &featureLevel,
            m_Context.GetAddressOf()
        );

        // Retry without debug layer if Graphics Tools optional feature is not installed on Windows
        if (FAILED(hr) && (createDeviceFlags & D3D11_CREATE_DEVICE_DEBUG)) {
            createDeviceFlags &= ~D3D11_CREATE_DEVICE_DEBUG;
            hr = D3D11CreateDeviceAndSwapChain(
                nullptr,
                D3D_DRIVER_TYPE_HARDWARE,
                nullptr,
                createDeviceFlags,
                featureLevels,
                static_cast<UINT>(sizeof(featureLevels) / sizeof(featureLevels[0])),
                D3D11_SDK_VERSION,
                &sd,
                m_SwapChain.GetAddressOf(),
                m_Device.GetAddressOf(),
                &featureLevel,
                m_Context.GetAddressOf()
            );
        }

        // Fallback to WARP software adapter if no hardware GPU is available
        if (FAILED(hr)) {
            hr = D3D11CreateDeviceAndSwapChain(
                nullptr,
                D3D_DRIVER_TYPE_WARP,
                nullptr,
                0,
                featureLevels,
                static_cast<UINT>(sizeof(featureLevels) / sizeof(featureLevels[0])),
                D3D11_SDK_VERSION,
                &sd,
                m_SwapChain.GetAddressOf(),
                m_Device.GetAddressOf(),
                &featureLevel,
                m_Context.GetAddressOf()
            );
        }

        if (FAILED(hr)) {
            throw std::runtime_error("DX11Renderer: D3D11CreateDeviceAndSwapChain failed.");
        }

        // Query GPU adapter name
        Microsoft::WRL::ComPtr<IDXGIDevice> dxgiDevice;
        if (SUCCEEDED(m_Device.As(&dxgiDevice))) {
            Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
            if (SUCCEEDED(dxgiDevice->GetAdapter(adapter.GetAddressOf()))) {
                DXGI_ADAPTER_DESC desc{};
                if (SUCCEEDED(adapter->GetDesc(&desc))) {
                    int len = WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, nullptr, 0, nullptr, nullptr);
                    if (len > 1) {
                        m_AdapterName.resize(static_cast<size_t>(len - 1));
                        WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, m_AdapterName.data(), len, nullptr, nullptr);
                    }
                }
            }
        }

        CreateRenderTarget();
        LAEEB_LOG_INFO("DirectX 11 Renderer initialized on GPU: ", m_AdapterName, " (", m_Width, "x", m_Height, ")");
    }

    DX11Renderer::~DX11Renderer() {
        CleanupRenderTarget();
        if (m_Context) {
            m_Context->ClearState();
            m_Context->Flush();
        }
        LAEEB_LOG_INFO("DirectX 11 Renderer shut down.");
    }

    void DX11Renderer::CreateRenderTarget() {
        Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
        HRESULT hr = m_SwapChain->GetBuffer(0, IID_PPV_ARGS(backBuffer.GetAddressOf()));
        if (FAILED(hr)) {
            throw std::runtime_error("DX11Renderer: Failed to acquire swapchain back buffer.");
        }
        hr = m_Device->CreateRenderTargetView(backBuffer.Get(), nullptr, m_BackBufferRTV.GetAddressOf());
        if (FAILED(hr)) {
            throw std::runtime_error("DX11Renderer: Failed to create back buffer RenderTargetView.");
        }
    }

    void DX11Renderer::CleanupRenderTarget() {
        m_BackBufferRTV.Reset();
    }

    void DX11Renderer::BeginFrame(float r, float g, float b, float a) {
        BindBackBuffer();
        const float clearColor[4] = { r, g, b, a };
        m_Context->ClearRenderTargetView(m_BackBufferRTV.Get(), clearColor);
    }

    void DX11Renderer::BindBackBuffer() {
        ID3D11RenderTargetView* rtv = m_BackBufferRTV.Get();
        m_Context->OMSetRenderTargets(1, &rtv, nullptr);

        D3D11_VIEWPORT vp{};
        vp.TopLeftX = 0.0f;
        vp.TopLeftY = 0.0f;
        vp.Width    = static_cast<float>(m_Width);
        vp.Height   = static_cast<float>(m_Height);
        vp.MinDepth = 0.0f;
        vp.MaxDepth = 1.0f;
        m_Context->RSSetViewports(1, &vp);
    }

    void DX11Renderer::EndFrame(bool vsync) {
        m_SwapChain->Present(vsync ? 1 : 0, 0);
    }

    void DX11Renderer::Resize(uint32_t width, uint32_t height) {
        if (width == 0 || height == 0 || !m_SwapChain) return;
        if (width == m_Width && height == m_Height) return;

        m_Width  = width;
        m_Height = height;

        m_Context->OMSetRenderTargets(0, nullptr, nullptr);
        CleanupRenderTarget();

        HRESULT hr = m_SwapChain->ResizeBuffers(0, m_Width, m_Height, DXGI_FORMAT_UNKNOWN, 0);
        if (SUCCEEDED(hr)) {
            CreateRenderTarget();
            LAEEB_LOG_INFO("DX11 SwapChain resized to ", m_Width, "x", m_Height);
        } else {
            LAEEB_LOG_ERROR("DX11 SwapChain ResizeBuffers failed!");
        }
    }

} // namespace LAEEB
#endif
