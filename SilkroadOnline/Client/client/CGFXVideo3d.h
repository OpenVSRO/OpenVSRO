#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3d9.h>
#include <d3dx9math.h>       // D3DXMATRIX, D3DXVECTOR3
#include "CD3DApplication.h"
#include "SGFXCamera.h"

class CMsgHandler;

// CGFXVideo3d (RTTI .?AVCGFXVideo3d@@, vftable 0xE0963C, 37 slots; base CD3DApplication). sizeof
// 0xB90 (CGame::InitializeGame 0x841A60 allocates 0xB90 bytes, then this constructor 0xBAE0D0). The
// Direct3D video object of the client (source folder gfxmainframe): it owns the device through its
// CD3DApplication base, adapts the framework to a window it does not create (InitializeDisplay, slot
// 17), changes / restores the display mode, gamma ramp and the Sticky Keys shortcut, and gives the
// game the per-frame scene bracket (BeginScene / EndScene / Present), the camera transforms and the
// screen projection. The only instance is g_pCamera (0x0110F7EC). The framework's scene hooks
// (slots 4..11) are not overridden: the main frame drives each frame through its graphics messages.
//
// Vtable 0xE0963C (slot: address name), [inherited from CD3DApplication]:
//   0 0xBAD910 ToggleFullscreen         [1 0xBB03C0 AdjustWindowForChange]  [2 0xBB1340 UpdateStats]
//   3 0xBAD890 ConfirmDevice            [4..11 0xBADFF0..0xBAE060 scene hooks]
//  [12 0xBB1E30 Create] [13 0xBB1D20 Run] [14 0xBB2030 MsgProc] [15 0xBB0450 Pause]
//  16 0xBAEDC0 scalar deleting dtor (body 0xBAEC30)
//  17 0xBAE370 InitializeDisplay        18 0xBAD580 ReturnTrue            19 0xBAD6C0 GetScreenRect
//  20 0xBAD590 SetResolution            21 0xBAD6A0 GetResolution         22 0xBAD6F0 GetViewportSize
//  23 0xBAECB0 ApplyCameraTransforms    24 0xBAD740 GetCamera             25 0xBAED40 BeginScene
//  26 0xBAD750 EndScene                 27 0xBAD770 Present               28 0xBAD7B0 SetClearColor
//  29 0xBAD7D0 GetDevice                30 0xBAD7E0 GetUserParam          31 0xBAD7F0 SetUserParam
//  32 0xBAEA20 ScreenToViewRay          33 0xBAEAD0 ProjectVertices       34 0xBAD840 ComputeProjectionScale
//  35 0xBAD810 SetTransform             36 0xBAD800 GetWorldViewProjectionMatrix
class CGFXVideo3d : public CD3DApplication
{
public:
    // 0x00BAE0D0: camera at (0, 0, -100) looking at the origin, g_pCamera = this, g_matIdentity, depth
    // buffer with at least 16 bits, mixed vertex processing.
    CGFXVideo3d();
    // vslot 16: 0x00BAEDC0 (body 0x00BAEC30) -- release the device and the display, g_pCamera = NULL.
    virtual ~CGFXVideo3d();

    // vslot 0: 0x00BAD910 -- with m_bManageDisplayMode: switch the display mode and window style
    // only (no device reset); otherwise the framework's toggle. Then one cleared frame.
    virtual HRESULT ToggleFullscreen();
    // vslot 3: 0x00BAD890 -- no pure device, no hardware vertex processing; the back-buffer format
    // must be a post-pixel-shader-blending render target; textures need alpha (or alpha palettes).
    virtual HRESULT ConfirmDevice(D3DCAPS9* pCaps, DWORD dwBehavior, D3DFORMAT adapterFormat,
                                  D3DFORMAT backBufferFormat);

    // vslot 17: 0x00BAE370 -- take over hWnd (created by the game), keep the sink of the device
    // messages (the main frame's CMsgHandler), save gamma / display mode / Sticky Keys, create
    // Direct3D, enumerate, choose the settings and create the device (1024 x 768 by default).
    virtual bool    InitializeDisplay(HWND hWnd, CMsgHandler* pSink, DWORD dwUserParam);
    // vslot 18: 0x00BAD580 -- returns 1.
    virtual bool    ReturnTrue();
    // vslot 19: 0x00BAD6C0 -- {0, 0, resolution}.
    virtual RECT    GetScreenRect();
    // vslot 20: 0x00BAD590 -- new back-buffer size (fullscreen with m_bManageDisplayMode: display mode
    // too), Reset, then message 0x80A (width, height) to the sink.
    virtual bool    SetResolution(DWORD dwWidth, DWORD dwHeight);
    // vslot 21: 0x00BAD6A0
    virtual SIZE    GetResolution();
    // vslot 22: 0x00BAD6F0 -- the device viewport size (the resolution when GetViewport fails).
    virtual SIZE    GetViewportSize();
    // vslot 23: 0x00BAECB0 -- copy the camera, set view / projection / world (identity) and keep
    // world * view * projection.
    virtual void    ApplyCameraTransforms(const SGFXCamera* pCamera);
    // vslot 24: 0x00BAD740 (index name GetViewMatrix): the camera the transforms came from.
    virtual SGFXCamera* GetCamera();
    // vslot 25: 0x00BAED40 -- recover a lost device, Clear (target only after SetClearColor), BeginScene;
    // false when the frame cannot be drawn.
    virtual bool    BeginScene();
    // vslot 26: 0x00BAD750
    virtual bool    EndScene();
    // vslot 27: 0x00BAD770 -- false (and m_bDeviceLost) when the device was lost.
    virtual bool    Present(const RECT* pSourceRect, const RECT* pDestRect, HWND hDestWindowOverride,
                            const RGNDATA* pDirtyRegion);
    // vslot 28: 0x00BAD7B0 -- the colour of the next frame's target clear.
    virtual void    SetClearColor(D3DCOLOR dwColor);
    // vslot 29: 0x00BAD7D0
    virtual IDirect3DDevice9* GetDevice();
    // vslots 30 / 31: 0x00BAD7E0 / 0x00BAD7F0 -- the InitializeDisplay parameter (SetUserParam returns 1).
    virtual DWORD   GetUserParam();
    virtual bool    SetUserParam(DWORD dwUserParam);
    // vslot 32: 0x00BAEA20 -- orthographic camera only: the view-space point of a screen point.
    virtual bool    ScreenToViewRay(float fScreenX, float fScreenY, D3DXVECTOR3* pOut);
    // vslot 33: 0x00BAEAD0 -- project nCount points to screen coordinates (x, y in pixels, z depth);
    // optionally also their normalised device coordinates.
    virtual void    ProjectVertices(bool bUseAux2View, D3DXVECTOR3* pScreenOut, D3DXVECTOR3* pNdcOut,
                                    const D3DXVECTOR3* pIn, int nCount);
    // vslot 34: 0x00BAD840 -- perspective: (proj._11 * fScale, proj._22 * fScale, 0); orthographic:
    // ScreenToViewRay(0, 0).
    virtual bool    ComputeProjectionScale(D3DXVECTOR3* pOut, float fScale);
    // vslot 35: 0x00BAD810
    virtual HRESULT SetTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX* pMatrix);
    // vslot 36: 0x00BAD800
    virtual D3DXMATRIX* GetWorldViewProjectionMatrix();

    // 0x00BAE290: restore the device (Reset), the gamma ramp, the display mode and Sticky Keys, and
    // release Direct3D. Also called by the client's unhandled-exception filter.
    void ReleaseDisplay();
    // 0x00BAE9A0: m_bDeviceLost recovery (Reset when the device can be reset). false = do not draw.
    bool CheckDeviceState();

    // 0x00BAD490 (index: free): ChangeDisplaySettings with a debug-log line per result; always TRUE.
    static BOOL __stdcall ChangeDisplaySettingsWithLog(DEVMODEA* pDevMode, DWORD dwFlags);

public:
    DWORD       m_dwUserParam;          // +0x34C InitializeDisplay's third argument (CGame passes 0)
    int         m_nResolutionX;         // +0x350 1024 by default
    int         m_nResolutionY;         // +0x354 768
    D3DCOLOR    m_dwClearColor;         // +0x358
    SGFXCamera  m_Camera;               // +0x35C the camera of the last ApplyCameraTransforms
    BYTE        m_byReserved4B0;        // +0x4B0 constructor 0, no other access
    BYTE        m_bClearTarget;         // +0x4B1 the next BeginScene also clears the render target
    DEVMODEA    m_savedDevMode;         // +0x4B4 the display mode at InitializeDisplay
    D3DXMATRIX  m_matWorldViewProj;     // +0x550
    WORD        m_gammaRamp[3][256];    // +0x590 the gamma ramp at InitializeDisplay
};

C_ASSERT(offsetof(CGFXVideo3d, m_dwUserParam) == (sizeof(void*) == 8 ? 952 : 0x34C));
C_ASSERT(offsetof(CGFXVideo3d, m_nResolutionX) == (sizeof(void*) == 8 ? 956 : 0x350));
C_ASSERT(offsetof(CGFXVideo3d, m_dwClearColor) == (sizeof(void*) == 8 ? 964 : 0x358));
C_ASSERT(offsetof(CGFXVideo3d, m_Camera) == (sizeof(void*) == 8 ? 968 : 0x35C));
C_ASSERT(offsetof(CGFXVideo3d, m_byReserved4B0) == (sizeof(void*) == 8 ? 1308 : 0x4B0));
C_ASSERT(offsetof(CGFXVideo3d, m_bClearTarget) == (sizeof(void*) == 8 ? 1309 : 0x4B1));
C_ASSERT(offsetof(CGFXVideo3d, m_savedDevMode) == (sizeof(void*) == 8 ? 1312 : 0x4B4));
C_ASSERT(offsetof(CGFXVideo3d, m_matWorldViewProj) == (sizeof(void*) == 8 ? 1468 : 0x550));
C_ASSERT(offsetof(CGFXVideo3d, m_gammaRamp) == (sizeof(void*) == 8 ? 1532 : 0x590));
C_ASSERT(sizeof(CGFXVideo3d) == (sizeof(void*) == 8 ? 3072 : 0xB90));

// The video object (0x0110F7EC; the constructor sets it, CGame::InitializeGame stores it too).
// Defined with the other gfxmainframe globals in CGFXMainFrame.cpp.
extern CGFXVideo3d* g_pCamera;

// The world matrix ApplyCameraTransforms sets (0x011113F8; an identity matrix written by the
// constructor).
extern D3DXMATRIX g_matIdentity;
