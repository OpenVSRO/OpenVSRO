#include "GfxDevice.h"
#include "CD3D11Backend.h"
#include "CD3D11Buffer.h"
#include <d3d10.h>          // ID3D10Multithread

CD3D11StateMgr g_gfxStates;

namespace
{
    CD3D11Backend s_backend;
    CD3D11Surface* s_backBuffer = NULL;
    CD3D11Surface* s_depth = NULL;
    bool s_vsync = true;

    HRESULT CreateTargets(UINT width, UINT height)
    {
        s_backBuffer = CD3D11Surface::Wrap(s_backend.BackBuffer());
        s_depth = CD3D11Surface::CreateDepth(s_backend.Device(), width, height, D3DFMT_D24S8);
        if (!s_backBuffer || !s_depth)
            return E_FAIL;
        g_gfxStates.SetDepthStencilSurface(s_depth);
        g_gfxStates.SetRenderTarget(0, s_backBuffer);
        return S_OK;
    }

    void ReleaseTargets()
    {
        g_gfxStates.SetRenderTarget(0, NULL);
        g_gfxStates.SetDepthStencilSurface(NULL);
        if (s_backend.Context())
            s_backend.Context()->OMSetRenderTargets(0, NULL, NULL);
        if (s_backBuffer)
            s_backBuffer->Release();
        if (s_depth)
            s_depth->Release();
        s_backBuffer = s_depth = NULL;
    }
}

namespace gfx
{
    HRESULT CreateDevice(HWND window, UINT width, UINT height, bool windowed, ID3D11Device** device)
    {
        DestroyDevice();
        HRESULT hr = s_backend.Initialize(window, width, height, windowed);
        if (FAILED(hr))
            return hr;
        // Textures are also created on the texture loading thread.
        ID3D10Multithread* multithread = NULL;
        if (SUCCEEDED(s_backend.Context()->QueryInterface(__uuidof(ID3D10Multithread),
                                                          reinterpret_cast<void**>(&multithread))))
        {
            multithread->SetMultithreadProtected(TRUE);
            multithread->Release();
        }
        hr = g_gfxStates.Initialize(s_backend.Device(), s_backend.Context());
        if (SUCCEEDED(hr))
            hr = CreateTargets(width, height);
        if (FAILED(hr))
        {
            DestroyDevice();
            return hr;
        }
        s_backend.Device()->AddRef();           // the caller releases it
        *device = s_backend.Device();
        return S_OK;
    }

    HRESULT ResetDevice(UINT width, UINT height, bool windowed)
    {
        ReleaseTargets();
        g_gfxStates.ResetStates();
        s_backend.SetFullscreen(!windowed);
        HRESULT hr = s_backend.Resize(width, height);
        if (SUCCEEDED(hr))
            hr = CreateTargets(width, height);
        return hr;
    }

    void DestroyDevice()
    {
        CD3D11Texture::ClearSharedCache();
        CD3D11Buffer::ClearGpuPool();
        ReleaseTargets();
        g_gfxStates.Shutdown();
        s_backend.Shutdown();
    }

    HRESULT Present()
    {
        return s_backend.Present(s_vsync ? 1 : 0);
    }

    void SetVsync(bool vsync)
    {
        s_vsync = vsync;
    }

    HRESULT GetBackBuffer(CD3D11Surface** surface)
    {
        if (!surface || !s_backBuffer)
            return E_FAIL;
        s_backBuffer->AddRef();
        *surface = s_backBuffer;
        return S_OK;
    }

    UINT AvailableTextureMemory()
    {
        UINT result = 0;
        IDXGIDevice* device = NULL;
        IDXGIAdapter* adapter = NULL;
        if (s_backend.Device() &&
            SUCCEEDED(s_backend.Device()->QueryInterface(__uuidof(IDXGIDevice),
                                                         reinterpret_cast<void**>(&device))) &&
            SUCCEEDED(device->GetAdapter(&adapter)))
        {
            DXGI_ADAPTER_DESC desc;
            if (SUCCEEDED(adapter->GetDesc(&desc)))
                result = static_cast<UINT>(desc.DedicatedVideoMemory);
        }
        if (adapter)
            adapter->Release();
        if (device)
            device->Release();
        return result;
    }
}
