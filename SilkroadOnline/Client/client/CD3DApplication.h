#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3d9.h>            // IDirect3D9, IDirect3DDevice9, D3DPRESENT_PARAMETERS, D3DCAPS9
#include "CD3DEnumeration.h"
#include "CD3DSettings.h"

class CMsgHandler;

// CD3DApplication (RTTI .?AVCD3DApplication@@, vftable 0xE095EC, 17 slots). Polymorphic root, no
// base. sizeof 0x34C (the constructor's last write is +0x348; CGFXVideo3d's own members start at
// +0x34C). The application class of the DirectX 9 SDK sample framework (d3dapp.cpp; class, member and
// method names as in the SDK) as modified for the client:
//   - ToggleFullscreen, AdjustWindowForChange and UpdateStats are virtual (slots 0..2);
//   - the scene hooks (OneTimeSceneInit .. FinalCleanup) stay empty: the device-object events go as
//     messages to a sink (m_pSink, the main frame's CMsgHandler; D3DAPPMSG_* below) instead;
//   - the device is created multithreaded with mixed vertex processing for every hardware type, and
//     the device pointer and caps are published to g_pd3dDevice / g_d3dCaps;
//   - the back-buffer size is published to the g_nBackBuffer* / g_fBackBuffer* globals.
// The only instance is the CGFXVideo3d object (g_pCamera). The client drives its own window and frame
// loop (CGFXMainFrame); Create / Run / MsgProc / Render3DEnvironment are the framework's unused paths.
//
// Vtable 0xE095EC (slot: address name):
//   0 0xBB1A30 ToggleFullscreen          1 0xBB03C0 AdjustWindowForChange    2 0xBB1340 UpdateStats
//   3 0xBADFE0 ConfirmDevice             4..11 0xBADFF0..0xBAE060 OneTimeSceneInit, InitDeviceObjects,
//   RestoreDeviceObjects, FrameMove, Render, InvalidateDeviceObjects, DeleteDeviceObjects, FinalCleanup
//  12 0xBB1E30 Create                   13 0xBB1D20 Run                     14 0xBB2030 MsgProc
//  15 0xBB0450 Pause                    16 0xBAE070 scalar deleting dtor (dtor body 0xBADFD0)
class CD3DApplication
{
public:
    // Messages sent to m_pSink (CMsgHandler slot 0, wParam / lParam as noted). The receiver is
    // CGFXMainFrame::HandleMessage; 0x802 is its GFXMSG_DEVICE_RESET.
    enum
    {
        D3DAPPMSG_INIT_DEVICE_OBJECTS    = 0x800,   // the device was created (SDK InitDeviceObjects)
        D3DAPPMSG_INVALIDATE_DEVICE_OBJECTS = 0x801, // before Reset / release (SDK InvalidateDeviceObjects)
        D3DAPPMSG_RESTORE_DEVICE_OBJECTS = 0x802,   // after Reset / creation: back-buffer width, height
        D3DAPPMSG_DELETE_DEVICE_OBJECTS  = 0x803,   // before the device is released (SDK DeleteDeviceObjects)
    };

    // The framework's error codes (DisplayErrorMsg texts).
    static const HRESULT D3DAPPERR_NODIRECT3D          = (HRESULT)0x82000001L;
    static const HRESULT D3DAPPERR_NOWINDOW            = (HRESULT)0x82000002L;
    static const HRESULT D3DAPPERR_NOCOMPATIBLEDEVICES = (HRESULT)0x82000003L;
    static const HRESULT D3DAPPERR_NOWINDOWABLEDEVICES = (HRESULT)0x82000004L;
    static const HRESULT D3DAPPERR_NOHARDWAREDEVICE    = (HRESULT)0x82000005L;
    static const HRESULT D3DAPPERR_HALNOTCOMPATIBLE    = (HRESULT)0x82000006L;
    static const HRESULT D3DAPPERR_NOWINDOWEDHAL       = (HRESULT)0x82000007L;
    static const HRESULT D3DAPPERR_NODESKTOPHAL        = (HRESULT)0x82000008L;
    static const HRESULT D3DAPPERR_NOHALTHISMODE       = (HRESULT)0x82000009L;
    static const HRESULT D3DAPPERR_NONZEROREFCOUNT     = (HRESULT)0x8200000AL;
    static const HRESULT D3DAPPERR_MEDIANOTFOUND       = (HRESULT)0x8200000BL;
    static const HRESULT D3DAPPERR_RESETFAILED         = (HRESULT)0x8200000CL;
    static const HRESULT D3DAPPERR_NULLREFDEVICE       = (HRESULT)0x8200000DL;

    // DisplayErrorMsg message kinds.
    enum APPMSGTYPE
    {
        MSG_NONE,                // 0 show the message only
        MSGERR_APPMUSTEXIT,      // 1 show it, then close the window (fatal: shown once)
        MSGWARN_SWITCHEDTOREF,   // 2 show it with the "switching to the reference rasterizer" note
    };

    // 0x00BB0910: defaults (windowed, frame moving, 400 x 300 "D3D9 Application"), g_pD3DApp = this,
    // then Pause(true) -- the application starts paused until Create / the owner un-pauses it.
    CD3DApplication();

    // vslot 0: 0x00BB1A30 -- switch between windowed and fullscreen (Reset when the adapter and device
    // type stay, otherwise a full re-initialisation). Fails over to windowed mode.
    virtual HRESULT ToggleFullscreen();
    // vslot 1: 0x00BB03C0 -- window style / menu for the mode in m_bWindowed.
    virtual HRESULT AdjustWindowForChange();
    // vslot 2: 0x00BB1340 -- once a second: m_fFPS and m_strFrameStats.
    virtual void    UpdateStats();
    // vslot 3: 0x00BADFE0 -- accept every device.
    virtual HRESULT ConfirmDevice(D3DCAPS9* pCaps, DWORD dwBehavior, D3DFORMAT adapterFormat,
                                  D3DFORMAT backBufferFormat);
    // vslots 4..11: 0x00BADFF0 .. 0x00BAE060 -- empty scene hooks (S_OK).
    virtual HRESULT OneTimeSceneInit();
    virtual HRESULT InitDeviceObjects();
    virtual HRESULT RestoreDeviceObjects();
    virtual HRESULT FrameMove();
    virtual HRESULT Render();
    virtual HRESULT InvalidateDeviceObjects();
    virtual HRESULT DeleteDeviceObjects();
    virtual HRESULT FinalCleanup();
    // vslot 12: 0x00BB1E30 -- create Direct3D, enumerate, create the "D3D Window" when none is set,
    // choose the settings and initialise the device.
    virtual HRESULT Create(HINSTANCE hInstance);
    // vslot 13: 0x00BB1D20 -- the framework message loop (renders while active).
    virtual INT     Run();
    // vslot 14: 0x00BB2030 -- the framework window procedure.
    virtual LRESULT MsgProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    // vslot 15: 0x00BB0450 -- nested pause counter; m_bActive and the timer follow it.
    virtual void    Pause(bool bPause);
    // vslot 16: 0x00BAE070 (body 0x00BADFD0) -- only the enumeration has a destructor.
    virtual ~CD3DApplication();

    // 0x00BB0550: the message box for an HRESULT; MSGERR_APPMUSTEXIT closes the window. Returns hr.
    HRESULT DisplayErrorMsg(HRESULT hr, DWORD dwType);
    // 0x00BB1070: m_d3dpp from m_d3dSettings and the window.
    void    BuildPresentParamsFromSettings();
    // 0x00BB0A30 / 0x00BB0C10: pick the best windowed / fullscreen device combo (and display mode).
    bool    FindBestWindowedMode(bool bRequireHAL, bool bRequireREF);
    bool    FindBestFullscreenMode(bool bRequireHAL, bool bRequireREF);
    // 0x00BB0EF0: both of the above; D3DAPPERR_NOCOMPATIBLEDEVICES when neither found anything.
    HRESULT ChooseInitialD3DSettings();
    // 0x00BB15C0: create the device for m_d3dSettings; falls back to the reference device.
    HRESULT Initialize3DEnvironment();
    // 0x00BB0F40: Reset the device when the client area changed size.
    HRESULT HandlePossibleSizeChange();
    // 0x00BB0150: Reset the device with m_d3dpp (error message boxes per D3DERR).
    HRESULT Reset3DEnvironment();
    // 0x00BB1BF0: the device-settings dialog, then a re-initialisation.
    HRESULT UserSelectNewDevice();
    // 0x00BB04B0: release the device (device-object messages first).
    void    Cleanup3DEnvironment();
    // 0x00BB1200: lost-device handling, FrameMove / Render / UpdateStats, Present.
    HRESULT Render3DEnvironment();

    // 0x00BB0090: the window procedure of the "D3D Window" class (forwards to g_pD3DApp->MsgProc).
    static LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    // 0x00BB00A0: CD3DEnumeration's confirm callback -- the behaviour flags of the vertex-processing
    // type, then g_pD3DApp->ConfirmDevice.
    static BOOL ConfirmDeviceHelper(D3DCAPS9* pCaps, UINT dwVertexProcessingType,
                                    D3DFORMAT adapterFormat, D3DFORMAT backBufferFormat);
    // 0x00BB0110 (the SDK's RestoreDeviceObjects step; sink in ecx): publish the back-buffer size and
    // send D3DAPPMSG_RESTORE_DEVICE_OBJECTS; returns the handler's AL (0 / 1, never a failure).
    static HRESULT NotifyBackBufferResize(CMsgHandler* pSink, int nWidth, int nHeight);

public:
    CD3DEnumeration       m_d3dEnumeration;            // +0x004
    CD3DSettings          m_d3dSettings;               // +0x034
    bool                  m_bWindowed;                 // +0x0A0
    bool                  m_bActive;                   // +0x0A1 pause count is 0
    bool                  m_bDeviceLost;               // +0x0A2 Present / Reset returned D3DERR_DEVICELOST
    bool                  m_bMinimized;                // +0x0A3
    bool                  m_bMaximized;                // +0x0A4
    bool                  m_bIgnoreSizeChange;         // +0x0A5 during ToggleFullscreen
    bool                  m_bDeviceObjectsInited;      // +0x0A6 D3DAPPMSG_INIT_DEVICE_OBJECTS sent
    bool                  m_bDeviceObjectsRestored;    // +0x0A7 D3DAPPMSG_RESTORE_DEVICE_OBJECTS succeeded
    bool                  m_bFrameMoving;              // +0x0A8
    bool                  m_bSingleStep;               // +0x0A9
    D3DPRESENT_PARAMETERS m_d3dpp;                     // +0x0AC
    HWND                  m_hWnd;                      // +0x0E4
    HWND                  m_hWndFocus;                 // +0x0E8
    HMENU                 m_hMenu;                     // +0x0EC the window menu while fullscreen
    IDirect3D9*           m_pD3D;                      // +0x0F0
    IDirect3DDevice9*     m_pd3dDevice;                // +0x0F4
    D3DCAPS9              m_d3dCaps;                   // +0x0F8
    D3DSURFACE_DESC       m_d3dsdBackBuffer;           // +0x228
    DWORD                 m_dwCreateFlags;             // +0x248 behaviour flags of CreateDevice
    DWORD                 m_dwWindowStyle;             // +0x24C the windowed style
    RECT                  m_rcWindowBounds;            // +0x250
    RECT                  m_rcWindowClient;            // +0x260
    FLOAT                 m_fTime;                     // +0x270
    FLOAT                 m_fElapsedTime;              // +0x274
    FLOAT                 m_fFPS;                      // +0x278
    char                  m_strDeviceStats[90];        // +0x27C "HAL (mixed vp): <adapter>"
    char                  m_strFrameStats[90];         // +0x2D6 "60.00 fps (1024x768), ..."
    const char*           m_strWindowTitle;            // +0x330
    DWORD                 m_dwCreationWidth;           // +0x334
    DWORD                 m_dwCreationHeight;          // +0x338
    bool                  m_bShowCursorWhenFullscreen; // +0x33C
    bool                  m_bClipCursorWhenFullscreen; // +0x33D
    bool                  m_bStartFullscreen;          // +0x33E
    CMsgHandler*          m_pSink;                     // +0x340 receives the D3DAPPMSG_* messages
    DWORD                 m_bManageDisplayMode;        // +0x344 CGame sets 1: CGFXVideo3d changes /
                                                       //        restores the display mode and gamma
    DWORD                 m_dwReserved348;             // +0x348 constructor 0, no other access
};

C_ASSERT(offsetof(CD3DApplication, m_d3dEnumeration) == (sizeof(void*) == 8 ? 8 : 0x004));
C_ASSERT(offsetof(CD3DApplication, m_d3dSettings) == (sizeof(void*) == 8 ? 80 : 0x034));
C_ASSERT(offsetof(CD3DApplication, m_bWindowed) == (sizeof(void*) == 8 ? 224 : 0x0A0));
C_ASSERT(offsetof(CD3DApplication, m_bSingleStep) == (sizeof(void*) == 8 ? 233 : 0x0A9));
C_ASSERT(offsetof(CD3DApplication, m_d3dpp) == (sizeof(void*) == 8 ? 240 : 0x0AC));
C_ASSERT(offsetof(CD3DApplication, m_hWnd) == (sizeof(void*) == 8 ? 304 : 0x0E4));
C_ASSERT(offsetof(CD3DApplication, m_pD3D) == (sizeof(void*) == 8 ? 328 : 0x0F0));
C_ASSERT(offsetof(CD3DApplication, m_pd3dDevice) == (sizeof(void*) == 8 ? 336 : 0x0F4));
C_ASSERT(offsetof(CD3DApplication, m_d3dCaps) == (sizeof(void*) == 8 ? 344 : 0x0F8));
C_ASSERT(offsetof(CD3DApplication, m_d3dsdBackBuffer) == (sizeof(void*) == 8 ? 648 : 0x228));
C_ASSERT(offsetof(CD3DApplication, m_dwCreateFlags) == (sizeof(void*) == 8 ? 680 : 0x248));
C_ASSERT(offsetof(CD3DApplication, m_rcWindowBounds) == (sizeof(void*) == 8 ? 688 : 0x250));
C_ASSERT(offsetof(CD3DApplication, m_rcWindowClient) == (sizeof(void*) == 8 ? 704 : 0x260));
C_ASSERT(offsetof(CD3DApplication, m_fTime) == (sizeof(void*) == 8 ? 720 : 0x270));
C_ASSERT(offsetof(CD3DApplication, m_strDeviceStats) == (sizeof(void*) == 8 ? 732 : 0x27C));
C_ASSERT(offsetof(CD3DApplication, m_strFrameStats) == (sizeof(void*) == 8 ? 822 : 0x2D6));
C_ASSERT(offsetof(CD3DApplication, m_strWindowTitle) == (sizeof(void*) == 8 ? 912 : 0x330));
C_ASSERT(offsetof(CD3DApplication, m_bShowCursorWhenFullscreen) == (sizeof(void*) == 8 ? 928 : 0x33C));
C_ASSERT(offsetof(CD3DApplication, m_bStartFullscreen) == (sizeof(void*) == 8 ? 930 : 0x33E));
C_ASSERT(offsetof(CD3DApplication, m_pSink) == (sizeof(void*) == 8 ? 936 : 0x340));
C_ASSERT(offsetof(CD3DApplication, m_bManageDisplayMode) == (sizeof(void*) == 8 ? 944 : 0x344));
C_ASSERT(offsetof(CD3DApplication, m_dwReserved348) == (sizeof(void*) == 8 ? 948 : 0x348));
C_ASSERT(sizeof(CD3DApplication) == (sizeof(void*) == 8 ? 952 : 0x34C));

// The Direct3D device of the application (0x0110F7CC; CD3DApplication::Initialize3DEnvironment sets
// it) and a copy of its caps (0x0110F690). Defined with the other gfxmainframe globals in
// CGFXMainFrame.cpp.
extern IDirect3DDevice9* g_pd3dDevice;
extern D3DCAPS9          g_d3dCaps;

// The back-buffer size (NotifyBackBufferResize; defined in CD3DApplication.cpp).
extern int   g_nBackBufferWidth;     // 0x00ED7CB8
extern int   g_nBackBufferHeight;    // 0x00ED7CBC
extern float g_fBackBufferWidth;     // 0x00ED7CC0
extern float g_fBackBufferHeight;    // 0x00ED7CC4
// The interface layout resolution (1600 x 1200) and the back buffer's scale against it (CGame sets
// the scale when the device is reset; defined in CD3DApplication.cpp next to the back-buffer size).
extern float g_fReferenceWidth;      // 0x00ED7CC8
extern float g_fReferenceHeight;     // 0x00ED7CCC
extern float g_fScreenScaleX;        // 0x00ED7CD0
extern float g_fScreenScaleY;        // 0x00ED7CD4

