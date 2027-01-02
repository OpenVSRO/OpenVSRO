#pragma once

#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include "CD3D11FrameStats.h"

// Independent renderer state. Keep this outside the layout-pinned client framework classes.
// This first backend milestone owns device/swap-chain lifecycle only; game draw calls still use
// the D3D9 path until their individual renderers are ported.
class CD3D11Backend
{
public:
    CD3D11Backend();
    ~CD3D11Backend();

    HRESULT Initialize(HWND window, UINT width, UINT height, bool windowed);
    HRESULT Resize(UINT width, UINT height);
    HRESULT Present(UINT syncInterval = 1);
    HRESULT Begin2D();
    HRESULT DrawQuad(float left, float top, float right, float bottom,
                     UINT32 color, ID3D11ShaderResourceView* texture = NULL);
    void End2D();
    void Shutdown();
    void SetFullscreen(bool fullscreen);

    ID3D11Device* Device() const { return m_device; }
    ID3D11DeviceContext* Context() const { return m_context; }
    ID3D11RenderTargetView* BackBuffer() const { return m_backBuffer; }
    bool IsInitialized() const { return m_swapChain != NULL; }

private:
    HRESULT CreateBackBuffer();
    HRESULT Create2DPipeline();

    struct Vertex
    {
        float x, y;
        UINT32 color;
        float u, v;
    };

    IDXGISwapChain* m_swapChain;
    ID3D11Device* m_device;
    ID3D11DeviceContext* m_context;
    ID3D11RenderTargetView* m_backBuffer;
    ID3D11VertexShader* m_vertexShader;
    ID3D11PixelShader* m_pixelShader;
    ID3D11InputLayout* m_inputLayout;
    ID3D11Buffer* m_vertexBuffer;
    ID3D11Buffer* m_screenSizeBuffer;
    ID3D11SamplerState* m_sampler;
    ID3D11BlendState* m_blendState;
    ID3D11ShaderResourceView* m_whiteTexture;
    UINT m_width;
    UINT m_height;
    bool m_in2D;
    CD3D11FrameStats m_frameStats;
};
