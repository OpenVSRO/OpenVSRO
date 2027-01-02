#include "client/renderer/GfxApp.h"
#include "client/renderer/GfxTypes.h"
#include "CRStateMgr.h"
#include "CGFXVideo3d.h"
#include "BSLib/BSDebug.h"   // BSDebugOutput (0x49D640)
#include "CMsgHandler.h"
#include <string.h>                 // memset

// Diagnostics (free): the BSTrace debug logger (variadic).

D3DXMATRIX g_matIdentity;           // 0x011113F8

namespace
{
    // The Sticky Keys state InitializeDisplay saves (its shortcut keys are switched off while the client
    // runs; ReleaseDisplay restores them).
    STICKYKEYS s_stickyKeys = { sizeof(STICKYKEYS), 0 };   // 0x011113E8
    DWORD      s_dwSavedStickyKeysFlags = 0;                // 0x011113F0
    BOOL       s_bStickyKeysSaved = FALSE;                  // not in the original: the flags are saved

    // Message 0x80A to the sink after SetResolution (wParam width, lParam height).
    const int GFXMSG_RESOLUTION_CHANGED = 0x80A;

    // The display-mode fields SetResolution / ToggleFullscreen change.
    const DWORD kDisplayModeFields = DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFREQUENCY;
}

// 0xBAD490
BOOL __stdcall CGFXVideo3d::ChangeDisplaySettingsWithLog(DEVMODEA* pDevMode, DWORD dwFlags)
{
    switch (ChangeDisplaySettingsA(pDevMode, dwFlags))
    {
    case DISP_CHANGE_SUCCESSFUL:  BSDebugOutput("DISP_CHANGE_SUCCESSFUL"); break;
    case DISP_CHANGE_RESTART:     BSDebugOutput("DISP_CHANGE_RESTART"); break;
    case DISP_CHANGE_BADFLAGS:    BSDebugOutput("DISP_CHANGE_BADFLAGS"); break;
    case DISP_CHANGE_BADPARAM:    BSDebugOutput("DISP_CHANGE_BADPARAM"); break;
    case DISP_CHANGE_FAILED:      BSDebugOutput("DISP_CHANGE_FAILED"); break;
    case DISP_CHANGE_BADMODE:     BSDebugOutput("DISP_CHANGE_BADMODE"); break;
    case DISP_CHANGE_NOTUPDATED:  BSDebugOutput("DISP_CHANGE_NOTUPDATED"); break;
    default:                      BSDebugOutput("ChangeDisplaySettings(default)"); break;
    }
    return TRUE;
}

// 0xBAE0D0
CGFXVideo3d::CGFXVideo3d()   // : CD3DApplication() 0xBB0910, m_Camera() 0xBAE0A0
{
    g_pCamera = this;

    m_Camera.vEye = D3DXVECTOR3(0.0f, 0.0f, -100.0f);
    m_Camera.vLookAt = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_Camera.vUp = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
    m_pSink = NULL;
    m_dwUserParam = 0;
    m_Camera.fPitch = 0.0f;
    m_Camera.fYaw = 0.0f;
    m_Camera.fRoll = 0.0f;
    m_Camera.fDistance = 100.0f;

    D3DXMatrixIdentity(&g_matIdentity);

    SetClearColor(0x007D7D7D);   // grey, no alpha
    m_byReserved4B0 = 0;

    m_d3dEnumeration.m_bUsesDepthBuffer = 1;
    m_d3dEnumeration.m_dwMinDepthBits = 16;   // CGame raises it to 24 after construction
    // m_d3dSettings.IsWindowed is not set yet (the settings are chosen in InitializeDisplay).
    if (m_d3dSettings.IsWindowed)
        m_d3dSettings.Windowed_VertexProcessingType = MIXED_VP;
    else
        m_d3dSettings.Fullscreen_VertexProcessingType = MIXED_VP;

    // The grey of SetClearColor above is overwritten: the clear colour stays black until the game sets
    // one.
    m_dwClearColor = 0;
    memset(&m_savedDevMode, 0, sizeof(m_savedDevMode));
    m_bClearTarget = 1;
}

// 0xBAEC30 (scalar deleting 0xBAEDC0)
CGFXVideo3d::~CGFXVideo3d()
{
    Cleanup3DEnvironment();
    ReleaseDisplay();
    g_pCamera = NULL;
}

// 0xBAE290
void CGFXVideo3d::ReleaseDisplay()
{
    // Put the device back into a usable state (fullscreen exit) through the global video object.
    if (g_pCamera)
    {
        GfxDevice* pDevice = g_pCamera->GetDevice();
        if (pDevice)
            gfx::ResetAppDevice(pDevice, &g_pCamera->m_d3dpp);
    }

    if (m_bManageDisplayMode)
    {
        HDC hScreenDC = GetDC(NULL);
        SetDeviceGammaRamp(hScreenDC, m_gammaRamp);
        ReleaseDC(NULL, hScreenDC);

        if (!m_bWindowed && m_savedDevMode.dmPelsWidth)
        {
            ChangeDisplaySettingsWithLog(&m_savedDevMode, CDS_RESET);
            memset(&m_savedDevMode, 0, sizeof(m_savedDevMode));
        }

        if (m_pD3D)
        {
            m_pD3D->Release();
            m_pD3D = NULL;
        }
    }

    // The Sticky Keys shortcut InitializeDisplay switched off comes back in every display mode (the
    // original restores it only with the fullscreen display mode).
    if (s_bStickyKeysSaved)
    {
        s_stickyKeys.cbSize = sizeof(STICKYKEYS);
        s_stickyKeys.dwFlags = s_dwSavedStickyKeysFlags;
        SystemParametersInfoA(SPI_SETSTICKYKEYS, sizeof(STICKYKEYS), &s_stickyKeys, 0);
        s_bStickyKeysSaved = FALSE;
    }
}

// 0xBAE370
bool CGFXVideo3d::InitializeDisplay(HWND hWnd, CMsgHandler* pSink, DWORD dwUserParam)
{
    HDC hScreenDC = GetDC(NULL);
    GetDeviceGammaRamp(hScreenDC, m_gammaRamp);
    ReleaseDC(NULL, hScreenDC);

    // Remember the desktop mode, then switch the desktop to 32 bits per pixel.
    memset(&m_savedDevMode, 0, sizeof(m_savedDevMode));
    EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &m_savedDevMode);
    DEVMODEA devMode = m_savedDevMode;
    devMode.dmBitsPerPel = 32;
    ChangeDisplaySettingsWithLog(&devMode, CDS_FULLSCREEN);

    m_hWnd = hWnd;
    m_pSink = pSink;
    m_dwUserParam = dwUserParam;
    m_nResolutionX = 1024;
    m_nResolutionY = 768;

    m_pD3D = Direct3DCreate9(D3D_SDK_VERSION);
    if (m_pD3D == NULL)
    {
        DisplayErrorMsg(D3DAPPERR_NODIRECT3D, MSGERR_APPMUSTEXIT);
        return false;
    }

    // Switch off the Sticky Keys shortcut (and its confirmation) while the client runs.
    s_stickyKeys.cbSize = sizeof(STICKYKEYS);
    SystemParametersInfoA(SPI_GETSTICKYKEYS, sizeof(STICKYKEYS), &s_stickyKeys, 0);
    s_dwSavedStickyKeysFlags = s_stickyKeys.dwFlags;
    s_bStickyKeysSaved = TRUE;
    s_stickyKeys.dwFlags &= ~(SKF_AVAILABLE | SKF_HOTKEYACTIVE);
    SystemParametersInfoA(SPI_SETSTICKYKEYS, sizeof(STICKYKEYS), &s_stickyKeys, 0);

    // The framework's Create without the window creation.
    m_d3dEnumeration.m_pD3D = m_pD3D;
    m_d3dEnumeration.m_ConfirmDeviceCallback = ConfirmDeviceHelper;
    HRESULT hr = m_d3dEnumeration.Enumerate();
    if (SUCCEEDED(hr))
    {
        if (m_hWndFocus == NULL)
            m_hWndFocus = m_hWnd;

        m_dwWindowStyle = GetWindowLongA(m_hWnd, GWL_STYLE);
        GetWindowRect(m_hWnd, &m_rcWindowBounds);
        GetClientRect(m_hWnd, &m_rcWindowClient);

        hr = ChooseInitialD3DSettings();
        if (SUCCEEDED(hr))
        {
            hr = Initialize3DEnvironment();
            if (SUCCEEDED(hr))
                return true;
        }
    }

    if (m_pD3D)
    {
        m_pD3D->Release();
        m_pD3D = NULL;
    }
    return DisplayErrorMsg(hr, MSGERR_APPMUSTEXIT) == S_OK;
}

// 0xBAD580
bool CGFXVideo3d::ReturnTrue()
{
    return true;
}

// 0xBAD6C0
RECT CGFXVideo3d::GetScreenRect()
{
    RECT rcScreen;
    rcScreen.left = 0;
    rcScreen.top = 0;
    rcScreen.right = m_nResolutionX;
    rcScreen.bottom = m_nResolutionY;
    return rcScreen;
}

// 0xBAD590
bool CGFXVideo3d::SetResolution(DWORD dwWidth, DWORD dwHeight)
{
    m_nResolutionX = dwWidth;
    m_nResolutionY = dwHeight;
    m_d3dpp.BackBufferWidth = dwWidth;
    m_d3dpp.BackBufferHeight = dwHeight;

    if (!m_bWindowed && m_bManageDisplayMode)
    {
        DEVMODEA devMode;
        memset(&devMode, 0, sizeof(devMode));
        devMode.dmDisplayFrequency = m_savedDevMode.dmDisplayFrequency;
        devMode.dmSize = sizeof(DEVMODEA);
        devMode.dmFields = kDisplayModeFields;
        devMode.dmBitsPerPel = 32;
        devMode.dmPelsWidth = dwWidth;
        devMode.dmPelsHeight = dwHeight;
        AdjustWindowForChange();
        ChangeDisplaySettingsWithLog(&devMode, CDS_FULLSCREEN);
        SetWindowPos(m_hWnd, HWND_NOTOPMOST, 0, 0, devMode.dmPelsWidth, devMode.dmPelsHeight,
                     SWP_NOSENDCHANGING);
    }

    Reset3DEnvironment();
    m_pSink->HandleMessage(GFXMSG_RESOLUTION_CHANGED, dwWidth, dwHeight);
    return true;
}

// 0xBAD6A0
SIZE CGFXVideo3d::GetResolution()
{
    SIZE resolution;
    resolution.cx = m_nResolutionX;
    resolution.cy = m_nResolutionY;
    return resolution;
}

// 0xBAD6F0
SIZE CGFXVideo3d::GetViewportSize()
{
    SIZE size;
    size.cy = m_nResolutionY;
    size.cx = m_nResolutionX;
    D3DVIEWPORT9 viewport;
    if (g_RStateMgr.GetViewport(&viewport) == D3D_OK)
    {
        size.cx = viewport.Width;
        size.cy = viewport.Height;
    }
    return size;
}

// 0xBAD740
SGFXCamera* CGFXVideo3d::GetCamera()
{
    return &m_Camera;
}

// 0xBAD750
bool CGFXVideo3d::EndScene()
{
    g_RStateMgr.EndScene();
    return true;
}

// 0xBAD770
bool CGFXVideo3d::Present(const RECT* pSourceRect, const RECT* pDestRect, HWND hDestWindowOverride,
                          const RGNDATA* pDirtyRegion)
{
    // Presents through the global device pointer (the same device as m_pd3dDevice).
    #ifdef OPENVSRO_CLIENT_RENDERER_DX11
    (void)pSourceRect, (void)pDestRect, (void)hDestWindowOverride, (void)pDirtyRegion;
    if (gfx::PresentFrame(g_pd3dDevice) != D3DERR_DEVICELOST)
#else
    if (g_pd3dDevice->Present(pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion) != D3DERR_DEVICELOST)
#endif
        return true;
    m_bDeviceLost = true;
    return false;
}

// 0xBAD7B0
void CGFXVideo3d::SetClearColor(D3DCOLOR dwColor)
{
    m_dwClearColor = dwColor;
    m_bClearTarget = 1;
}

// 0xBAD7D0
GfxDevice* CGFXVideo3d::GetDevice()
{
    return m_pd3dDevice;
}

// 0xBAD7E0
DWORD CGFXVideo3d::GetUserParam()
{
    return m_dwUserParam;
}

// 0xBAD7F0
bool CGFXVideo3d::SetUserParam(DWORD dwUserParam)
{
    m_dwUserParam = dwUserParam;
    return true;
}

// 0xBAD800
D3DXMATRIX* CGFXVideo3d::GetWorldViewProjectionMatrix()
{
    return &m_matWorldViewProj;
}

// 0xBAD810
HRESULT CGFXVideo3d::SetTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX* pMatrix)
{
    return g_RStateMgr.SetTransform(state, pMatrix);
}

// 0xBAD840
bool CGFXVideo3d::ComputeProjectionScale(D3DXVECTOR3* pOut, float fScale)
{
    if (!m_Camera.bPerspective)
        return ScreenToViewRay(0.0f, 0.0f, pOut);

    pOut->x = m_Camera.matProj._11 * fScale;
    pOut->y = fScale * m_Camera.matProj._22;
    pOut->z = 0.0f;
    return true;
}

// 0xBAD890
HRESULT CGFXVideo3d::ConfirmDevice(D3DCAPS9* pCaps, DWORD dwBehavior, D3DFORMAT adapterFormat,
                                   D3DFORMAT backBufferFormat)
{
    if (dwBehavior & D3DCREATE_PUREDEVICE)
        return E_FAIL;

    // The back buffer must be a render target that supports post-pixel-shader blending.
    if (FAILED(m_pD3D->CheckDeviceFormat(pCaps->AdapterOrdinal, pCaps->DeviceType, adapterFormat,
                                         D3DUSAGE_RENDERTARGET | D3DUSAGE_QUERY_POSTPIXELSHADER_BLENDING,
                                         D3DRTYPE_SURFACE, backBufferFormat)) ||
        (dwBehavior & D3DCREATE_HARDWARE_VERTEXPROCESSING))
    {
        return E_FAIL;
    }

    if (pCaps->TextureCaps & D3DPTEXTURECAPS_ALPHAPALETTE)
        return S_OK;
    return (pCaps->TextureCaps & D3DPTEXTURECAPS_ALPHA) ? S_OK : E_FAIL;
}

// 0xBAD910
HRESULT CGFXVideo3d::ToggleFullscreen()
{
    if (!m_bManageDisplayMode)
    {
        HRESULT hr = CD3DApplication::ToggleFullscreen();
        SetClearColor(0);
        if (BeginScene())
            EndScene();
        Present(NULL, NULL, NULL, NULL);
        return hr;
    }

    // The display mode and the window change; the device keeps its parameters.
    bool bWasWindowed = m_bWindowed;
    m_bWindowed = !m_bWindowed;
    if (bWasWindowed)
    {
        // Windowed -> fullscreen at the back-buffer size, 32 bits, the desktop refresh rate.
        DEVMODEA devMode;
        memset(&devMode, 0, sizeof(devMode));
        devMode.dmPelsHeight = m_d3dpp.BackBufferHeight;
        devMode.dmPelsWidth = m_d3dpp.BackBufferWidth;
        devMode.dmDisplayFrequency = m_savedDevMode.dmDisplayFrequency;
        devMode.dmSize = sizeof(DEVMODEA);
        devMode.dmFields = kDisplayModeFields;
        devMode.dmBitsPerPel = 32;
        AdjustWindowForChange();
        ChangeDisplaySettingsWithLog(&devMode, CDS_FULLSCREEN);
        SetWindowPos(m_hWnd, HWND_NOTOPMOST, 0, 0, devMode.dmPelsWidth, devMode.dmPelsHeight,
                     SWP_NOSENDCHANGING);
        gfx::SetDialogBoxMode(m_pd3dDevice, TRUE);
    }
    else
    {
        // Fullscreen -> windowed: the desktop mode back, a captioned window centred on the screen.
        gfx::SetDialogBoxMode(m_pd3dDevice, FALSE);
        LONG nWidth = m_d3dpp.BackBufferWidth;
        LONG nHeight = m_d3dpp.BackBufferHeight;
        ChangeDisplaySettingsWithLog(&m_savedDevMode, CDS_RESET);

        RECT rcDesktop;   // read but not used
        GetClientRect(GetDesktopWindow(), &rcDesktop);

        DWORD dwStyle = GetWindowLongA(m_hWnd, GWL_STYLE) | WS_CAPTION | WS_SYSMENU;
        SetWindowLongA(m_hWnd, GWL_STYLE, dwStyle);
        RECT rcWindow;
        rcWindow.left = 0;
        rcWindow.top = 0;
        rcWindow.right = nWidth;
        rcWindow.bottom = nHeight;
        AdjustWindowRect(&rcWindow, dwStyle, FALSE);
        int cx = rcWindow.right - rcWindow.left;
        int cy = rcWindow.bottom - rcWindow.top;
        int x = (GetSystemMetrics(SM_CXSCREEN) - cx) / 2;
        MoveWindow(m_hWnd, x, (GetSystemMetrics(SM_CYSCREEN) - cy) / 2, cx, cy, TRUE);
    }

    SetClearColor(0);
    if (BeginScene())
        EndScene();
    Present(NULL, NULL, NULL, NULL);
    return S_OK;
}

// 0xBAE9A0
bool CGFXVideo3d::CheckDeviceState()
{
    if (!m_bDeviceLost)
        return true;

    HRESULT hr = gfx::TestAppDevice(m_pd3dDevice);
    if (SUCCEEDED(hr))
    {
        m_bDeviceLost = false;
        return true;
    }
    if (hr == D3DERR_DEVICELOST)
        return true;   // still lost: the caller draws anyway (the device ignores it)
    if (hr == D3DERR_DEVICENOTRESET)
    {
        // Windowed: take the current desktop format for the back buffer.
        if (m_bWindowed)
        {
            D3DAdapterInfo* pAdapterInfo = m_d3dSettings.PAdapterInfo();
            m_pD3D->GetAdapterDisplayMode(pAdapterInfo->AdapterOrdinal, &m_d3dSettings.Windowed_DisplayMode);
            m_d3dpp.BackBufferFormat = m_d3dSettings.Windowed_DisplayMode.Format;
        }
        Reset3DEnvironment();
    }
    return false;
}

// 0xBAEA20
bool CGFXVideo3d::ScreenToViewRay(float fScreenX, float fScreenY, D3DXVECTOR3* pOut)
{
    SIZE viewport = GetViewportSize();
    if (m_Camera.bPerspective)
        return false;

    // Orthographic: both axes are scaled by the view width (fRoll holds it in orthographic mode).
    float fWidth = (float)viewport.cx;
    pOut->x = (fScreenX - (float)(viewport.cx / 2)) / fWidth * m_Camera.fRoll;
    pOut->y = -((fScreenY - (float)(viewport.cy / 2)) / fWidth * m_Camera.fRoll);
    pOut->z = 1.0f;
    return true;
}

// 0xBAEAD0
void CGFXVideo3d::ProjectVertices(bool bUseAux2View, D3DXVECTOR3* pScreenOut, D3DXVECTOR3* pNdcOut,
                                  const D3DXVECTOR3* pIn, int nCount)
{
    D3DXMATRIX matViewProj;
    D3DXMatrixMultiply(&matViewProj, bUseAux2View ? &m_Camera.matAux2 : &m_Camera.matView, &m_Camera.matProj);

    SIZE viewport = GetViewportSize();
    float fHalfWidth = (float)viewport.cx * 0.5f;
    float fHalfHeight = 0.5f * (float)viewport.cy;

    for (int i = 0; i < nCount; ++i)
    {
        D3DXVECTOR4 vClip;
        D3DXVec3Transform(&vClip, &pIn[i], &matViewProj);
        D3DXVECTOR3 vNdc(vClip.x / vClip.w, vClip.y / vClip.w, vClip.z / vClip.w);
        if (pNdcOut)
        {
            *pNdcOut = vNdc;
            ++pNdcOut;
        }
        pScreenOut[i].x = vNdc.x * fHalfWidth + fHalfWidth;
        pScreenOut[i].y = -(vNdc.y * fHalfHeight - fHalfHeight);
        pScreenOut[i].z = vNdc.z;
    }
}

// 0xBAECB0
void CGFXVideo3d::ApplyCameraTransforms(const SGFXCamera* pCamera)
{
    m_Camera = *pCamera;   // the camera's copy assignment (0x80BEB0)
    g_RStateMgr.SetTransform(D3DTS_VIEW, &pCamera->matView);
    g_RStateMgr.SetTransform(D3DTS_PROJECTION, &pCamera->matProj);
    g_RStateMgr.SetTransform(D3DTS_WORLD, &g_matIdentity);

    D3DXMATRIX matWorldView;
    D3DXMatrixMultiply(&matWorldView, &g_matIdentity, &pCamera->matView);
    D3DXMatrixMultiply(&m_matWorldViewProj, &matWorldView, &pCamera->matProj);
}

// 0xBAED40
bool CGFXVideo3d::BeginScene()
{
    if (m_bDeviceLost)
        Sleep(100);
    if (!CheckDeviceState())
        return false;

    DWORD dwClearFlags = m_bClearTarget ? (D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER) : D3DCLEAR_ZBUFFER;
    g_RStateMgr.Clear(0, NULL, dwClearFlags, m_dwClearColor, 1.0f, 0);
    if (FAILED(g_RStateMgr.BeginScene()))
        return false;

    m_bClearTarget = 0;
    return true;
}
