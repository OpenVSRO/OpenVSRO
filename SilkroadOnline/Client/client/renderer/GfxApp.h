#pragma once

// What the application frame (CD3DApplication, CGFXVideo3d) does with the device: create, reset,
// present, release. The parameters stay Direct3D 9's D3DPRESENT_PARAMETERS in both builds.
#include <d3d9.h>
#include "GfxTypes.h"
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
#include "GfxDevice.h"
#endif

namespace gfx
{
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    // The back buffer's size as D3D9 would fill it in (0 = the window's client area).
    inline void ResolveBackBufferSize(D3DPRESENT_PARAMETERS* pParams, HWND hWindow)
    {
        RECT rc = { 0 };
        GetClientRect(hWindow, &rc);
        if (!pParams->BackBufferWidth)
            pParams->BackBufferWidth = rc.right > 0 ? rc.right : 1;
        if (!pParams->BackBufferHeight)
            pParams->BackBufferHeight = rc.bottom > 0 ? rc.bottom : 1;
    }

    inline HRESULT CreateAppDevice(IDirect3D9*, UINT, D3DDEVTYPE, HWND hFocusWindow, DWORD,
                                   D3DPRESENT_PARAMETERS* pParams, GfxDevice** ppDevice)
    {
        const HWND hWindow = pParams->hDeviceWindow ? pParams->hDeviceWindow : hFocusWindow;
        ResolveBackBufferSize(pParams, hWindow);
        SetVsync(pParams->PresentationInterval != D3DPRESENT_INTERVAL_IMMEDIATE);
        return CreateDevice(hWindow, pParams->BackBufferWidth, pParams->BackBufferHeight,
                            pParams->Windowed != FALSE, ppDevice);
    }

    // The adapter's Direct3D 9 caps: the game sizes its bone palettes and picks formats from them.
    inline HRESULT GetAppDeviceCaps(IDirect3D9* pD3D, GfxDevice*, UINT nAdapter, D3DDEVTYPE type,
                                    D3DCAPS9* pCaps)
    {
        return pD3D->GetDeviceCaps(nAdapter, type, pCaps);
    }

    inline HRESULT ResetAppDevice(GfxDevice*, D3DPRESENT_PARAMETERS* pParams)
    {
        ResolveBackBufferSize(pParams, pParams->hDeviceWindow);
        SetVsync(pParams->PresentationInterval != D3DPRESENT_INTERVAL_IMMEDIATE);
        return ResetDevice(pParams->BackBufferWidth, pParams->BackBufferHeight, pParams->Windowed != FALSE);
    }

    inline void ReleaseAppDevice(GfxDevice* pDevice)
    {
        pDevice->Release();
        DestroyDevice();
    }

    inline HRESULT TestAppDevice(GfxDevice*) { return S_OK; }          // no lost devices in DXGI
    inline HRESULT PresentFrame(GfxDevice*) { return Present(); }
    inline HRESULT GetBackBuffer(GfxDevice*, GfxSurface** ppSurface) { return GetBackBuffer(ppSurface); }
    inline void UnbindTexture(GfxDevice*) { g_gfxStates.SetTexture(0, NULL); }
    // The Windows cursor stays in use, so there is no device cursor to show or move.
    inline void ShowDeviceCursor(GfxDevice*, BOOL) {}
    inline void SetDeviceCursorPosition(GfxDevice*, int, int) {}
    inline void SetDialogBoxMode(GfxDevice*, BOOL) {}
#else
    inline HRESULT CreateAppDevice(IDirect3D9* pD3D, UINT nAdapter, D3DDEVTYPE type, HWND hFocusWindow,
                                   DWORD dwBehavior, D3DPRESENT_PARAMETERS* pParams, GfxDevice** ppDevice)
    {
        return pD3D->CreateDevice(nAdapter, type, hFocusWindow, dwBehavior, pParams, ppDevice);
    }
    inline HRESULT GetAppDeviceCaps(IDirect3D9*, GfxDevice* pDevice, UINT, D3DDEVTYPE, D3DCAPS9* pCaps)
    {
        return pDevice->GetDeviceCaps(pCaps);
    }
    inline HRESULT ResetAppDevice(GfxDevice* pDevice, D3DPRESENT_PARAMETERS* pParams)
    {
        return pDevice->Reset(pParams);
    }
    inline void ReleaseAppDevice(GfxDevice* pDevice) { pDevice->Release(); }
    inline HRESULT TestAppDevice(GfxDevice* pDevice) { return pDevice->TestCooperativeLevel(); }
    inline HRESULT PresentFrame(GfxDevice* pDevice) { return pDevice->Present(NULL, NULL, NULL, NULL); }
    inline HRESULT GetBackBuffer(GfxDevice* pDevice, GfxSurface** ppSurface)
    {
        return pDevice->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, ppSurface);
    }
    inline void UnbindTexture(GfxDevice* pDevice) { pDevice->SetTexture(0, NULL); }
    inline void ShowDeviceCursor(GfxDevice* pDevice, BOOL bShow) { pDevice->ShowCursor(bShow); }
    inline void SetDeviceCursorPosition(GfxDevice* pDevice, int x, int y) { pDevice->SetCursorPosition(x, y, 0); }
    inline void SetDialogBoxMode(GfxDevice* pDevice, BOOL bEnable) { pDevice->SetDialogBoxMode(bEnable); }
#endif
}
