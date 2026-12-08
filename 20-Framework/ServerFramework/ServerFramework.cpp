#include "ServerFramework.h"

#include "BSNet/Msg/Msg.h"
#include "ServerApp.h"
#include "ServerConfig.h"
#include "ServerDataExtern.h"
#include "ServerFramework/UI/ServerFrameWindow.h"
#include "ServerFramework/UI/ServerUiExtern.h"

ServerFramework::CServerApp* g_pServerApp = NULL;
HMODULE g_hServerFrameworkRes = NULL;
DWORD g_dwSelfDivisionID = 0;
HWND g_hServerFrameWnd = NULL;
HANDLE g_hServerIOCP = NULL;
HANDLE g_hServerConsole = NULL;

int StrCmpI_Locale(const char* psz1, const char* psz2)
{
    int n2 = lstrlenA(psz2);
    int n1 = lstrlenA(psz1);
    return CompareStringA(0x400, NORM_IGNORECASE | NORM_IGNOREKANATYPE, psz1, n1, psz2, n2) - 2;
}

BOOL ServerFramework::CServerApp::PostQuit()
{
    if (g_ServerGlobals.bIOCPMode)
        return PostQueuedCompletionStatus(g_hServerIOCP, 0, 0, NULL);
    return PostMessageA(g_hServerFrameWnd, WM_CLOSE, 0, 0);
}

ServerFramework::CServerMoniterView* ServerFrameWindow_GetMonitorView()
{
    return g_pServerFrameWindow->m_pMoniterView;
}

BOOL SelfDivision_IsInGroup1()
{
    return g_dwSelfDivisionID == 6 || g_dwSelfDivisionID == 7 || g_dwSelfDivisionID == 12
        || g_dwSelfDivisionID == 8;
}

BOOL SelfDivision_IsInGroup2()
{
    return g_dwSelfDivisionID == 1 || g_dwSelfDivisionID == 4 || g_dwSelfDivisionID == 11
        || g_dwSelfDivisionID == 19 || g_dwSelfDivisionID == 20 || g_dwSelfDivisionID == 18
        || g_dwSelfDivisionID == 2 || g_dwSelfDivisionID == 31;
}

BOOL SelfDivision_IsInGroup3()
{
    return g_dwSelfDivisionID == 5 || g_dwSelfDivisionID == 9 || g_dwSelfDivisionID == 26
        || g_dwSelfDivisionID == 10 || g_dwSelfDivisionID == 3 || g_dwSelfDivisionID == 27
        || g_dwSelfDivisionID == 34;
}

BOOL IsSelfDivision_15_16()
{
    return g_dwSelfDivisionID == 15 || g_dwSelfDivisionID == 16;
}

BOOL IsSelfDivision_41_43_44()
{
    return g_dwSelfDivisionID == 41 || g_dwSelfDivisionID == 43 || g_dwSelfDivisionID == 44;
}

BOOL IsSelfDivision_13_14_17()
{
    return g_dwSelfDivisionID == 13 || g_dwSelfDivisionID == 14 || g_dwSelfDivisionID == 17;
}
