#include "DX11OffscreenViewport.h"

#ifdef _WIN32
#include "engine/core/Log.h"

namespace LAEEB {

    DX11OffscreenViewport::DX11OffscreenViewport(ID3D11Device* device)
        : m_Device(device) {}

    void DX11OffscreenViewport::Release() {
        m_ColorSRV.Reset();
        m_ColorRTV.Reset();
        m_ColorTexture.Reset();
        m_DepthDSV.Reset();
        m_DepthTexture.Reset();
    }

    void DX11OffscreenViewport::Resize(uint32_t width, uint32_t height) {
        if (!m_Device || width == 0 || height == 0) return;
        if (width == m_Width && height == m_Height && IsValid()) return;

        Release();
        m_Width  = width;
        m_Height = height;

        // Color render target texture (readable by ImGui as SRV)
        D3D11_TEXTURE2D_DESC colorDesc{};
        colorDesc.Width            = m_Width;
        colorDesc.Height           = m_Height;
        colorDesc.MipLevels        = 1;
        colorDesc.ArraySize        = 1;
        colorDesc.Format           = DXGI_FORMAT_R8G8B8A8_UNORM;
        colorDesc.SampleDesc.Count = 1;
        colorDesc.Usage            = D3D11_USAGE_DEFAULT;
        colorDesc.BindFlags        = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

        if (FAILED(m_Device->CreateTexture2D(&colorDesc, nullptr, m_ColorTexture.GetAddressOf()))) {
            LAEEB_LOG_ERROR("DX11OffscreenViewport: Failed to create color texture.");
            return;
        }
        if (FAILED(m_Device->CreateRenderTargetView(m_ColorTexture.Get(), nullptr, m_ColorRTV.GetAddressOf()))) {
            LAEEB_LOG_ERROR("DX11OffscreenViewport: Failed to create color RTV.");
            return;
        }
        if (FAILED(m_Device->CreateShaderResourceView(m_ColorTexture.Get(), nullptr, m_ColorSRV.GetAddressOf()))) {
            LAEEB_LOG_ERROR("DX11OffscreenViewport: Failed to create color SRV.");
            return;
        }

        // Depth texture (D32_FLOAT)
        D3D11_TEXTURE2D_DESC depthDesc{};
        depthDesc.Width            = m_Width;
        depthDesc.Height           = m_Height;
        depthDesc.MipLevels        = 1;
        depthDesc.ArraySize        = 1;
        depthDesc.Format           = DXGI_FORMAT_D32_FLOAT;
        depthDesc.SampleDesc.Count = 1;
        depthDesc.Usage            = D3D11_USAGE_DEFAULT;
        depthDesc.BindFlags        = D3D11_BIND_DEPTH_STENCIL;

        if (FAILED(m_Device->CreateTexture2D(&depthDesc, nullptr, m_DepthTexture.GetAddressOf()))) {
            LAEEB_LOG_ERROR("DX11OffscreenViewport: Failed to create depth texture.");
            return;
        }
        if (FAILED(m_Device->CreateDepthStencilView(m_DepthTexture.Get(), nullptr, m_DepthDSV.GetAddressOf()))) {
            LAEEB_LOG_ERROR("DX11OffscreenViewport: Failed to create depth DSV.");
            return;
        }

        LAEEB_LOG_INFO("DX11OffscreenViewport resized: ", m_Width, "x", m_Height);
    }

    void DX11OffscreenViewport::BindAndClear(ID3D11DeviceContext* ctx, float r, float g, float b, float a) {
        if (!ctx || !IsValid()) return;

        ID3D11RenderTargetView* rtv = m_ColorRTV.Get();
        ctx->OMSetRenderTargets(1, &rtv, m_DepthDSV.Get());

        D3D11_VIEWPORT vp{};
        vp.TopLeftX = 0.0f;
        vp.TopLeftY = 0.0f;
        vp.Width    = static_cast<float>(m_Width);
        vp.Height   = static_cast<float>(m_Height);
        vp.MinDepth = 0.0f;
        vp.MaxDepth = 1.0f;
        ctx->RSSetViewports(1, &vp);

        const float clearColor[4] = { r, g, b, a };
        ctx->ClearRenderTargetView(m_ColorRTV.Get(), clearColor);
        ctx->ClearDepthStencilView(m_DepthDSV.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
    }

} // namespace LAEEB
#endif
