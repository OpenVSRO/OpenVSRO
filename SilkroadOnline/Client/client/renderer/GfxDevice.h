#pragma once

// The CLIENT_RENDERER=dx11 build's device, swap chain and state manager. GfxDevice (ID3D11Device)
// creates resources; everything CRStateMgr does goes to g_gfxStates.
#include <windows.h>
#include "CD3D11StateMgr.h"

extern CD3D11StateMgr g_gfxStates;

namespace gfx
{
    // The device, a swap chain on window, its back buffer and a depth buffer, both bound.
    HRESULT CreateDevice(HWND window, UINT width, UINT height, bool windowed, ID3D11Device** device);
    // What IDirect3DDevice9::Reset did: the back buffer at a new size or window mode, and every state
    // back to its default.
    HRESULT ResetDevice(UINT width, UINT height, bool windowed);
    void DestroyDevice();
    HRESULT Present();
    void SetVsync(bool vsync);
    // The back buffer's surface; Release() when done.
    HRESULT GetBackBuffer(CD3D11Surface** surface);
    // The adapter's dedicated video memory, for the debug display.
    UINT AvailableTextureMemory();
}
