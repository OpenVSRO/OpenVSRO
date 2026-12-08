#include "NavMesh_New/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other CGame users)
#include "ClientResolution.h"
#include "CGame.h"                          // g_Game (its window), SetViewportAndNotifyGlobalWindows
#include "Client/Graphics/Device/CGFXVideo3d.h"                    // g_pCamera (windowed mode)
#include "Client/Interface/CNInterfaceResource.h"            // g_NInterfaceResource

namespace
{
    const LONG WINDOW_FRAME_STYLE = WS_CAPTION | WS_SYSMENU;   // 0xC80000
}

// 0x835510
void ApplyClientResolution(D3DDISPLAYMODE* pMode)
{
    if ( g_pCamera->m_bWindowed )
    {
        const LONG nWidth = pMode->Width;
        const LONG nHeight = pMode->Height;
        RECT rcDesktop;
        GetClientRect(GetDesktopWindow(), &rcDesktop);   // (not used)
        const LONG nStyle = WINDOW_FRAME_STYLE | GetWindowLongA(g_Game.GetHWnd(), GWL_STYLE);
        SetWindowLongA(g_Game.GetHWnd(), GWL_STYLE, nStyle);
        RECT rcWindow = { 0, 0, nWidth, nHeight };
        AdjustWindowRect(&rcWindow, GetWindowLongA(g_Game.GetHWnd(), GWL_STYLE), FALSE);
        const int nWindowWidth = rcWindow.right - rcWindow.left;
        const int nWindowHeight = rcWindow.bottom - rcWindow.top;
        const int nLeft = (GetSystemMetrics(SM_CXSCREEN) - nWindowWidth) / 2;
        const int nTop = (GetSystemMetrics(SM_CYSCREEN) - nWindowHeight) / 2;
        MoveWindow(g_Game.GetHWnd(), nLeft, nTop, nWindowWidth, nWindowHeight, TRUE);
    }
    const SIZE size = { (LONG)pMode->Width, (LONG)pMode->Height };
    g_NInterfaceResource.SetScreenSize(&size);
    SetViewportAndNotifyGlobalWindows(pMode);
}
