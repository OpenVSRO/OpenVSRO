#include "SR_UserLog.h"

#include <commctrl.h>
#include <string.h>
#include "Common/Framework/MassiveMsg.h"

ISMServerArchitecture* g_pSMArch;   // 0x100CD2A0
ISMNet* g_pSMNet;                   // 0x100CD2A4
static sSMCSetting* g_pSetting;     // 0x100CD2B0
static CSR_UserLog g_Plugin;        // 0x1010E330

// 0x10026A00
__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)
{
    if (pInfo->dwReserved == 1)
        return false;

    g_pSMArch = pInfo->pArch;
    g_pSMNet = pInfo->pNet;
    g_pfnSMLog = pInfo->pfnLog;
    g_pBSNet = g_pSMNet->GetNetEngine();
    g_pSetting = pInfo->pSetting;
    return g_Plugin.Create(pInfo);
}

// 0x10026B30
bool CSR_UserLog::Create(sPluginCreateInfo* pInfo)
{
    INITCOMMONCONTROLSEX controls = {sizeof(controls), 1343};
    pInfo->pPlugin = NULL;
    if (!InitCommonControlsEx(&controls) || !m_Window.Create(pInfo->hPlugin, pInfo->hParent))
    {
        if (::IsWindow(m_Window.m_hWnd))
            ::DestroyWindow(m_Window.m_hWnd);
        return false;
    }
    pInfo->pPlugin = this;
    strcpy_s(pInfo->pszName, MAX_PATH, "SR_UserLog");
    return true;
}

// 0x100269F0
HWND CSR_UserLog::GetHWnd()
{
    return m_Window.m_hWnd;
}

// 0x10026BA0
bool CSR_UserLog::OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive)
{
    return m_Window.OnMsg(pMsg, pMassive);
}

// 0x10026AE0
CSR_UserLog::~CSR_UserLog()
{
}

void CSR_UserLog::Destroy()
{
    // 0x10026B90 delegates cleanup of game log rows and reference data.
}
