#include "UserControl.h"

#include <commctrl.h>
#include <string.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"

ISMServerArchitecture*  g_pSMArch = NULL;       // 0x10081DCC
ISMNet*                 g_pSMNet = NULL;        // 0x10081DD0
sSMCSetting*            g_pSMSetting = NULL;    // 0x10081DDC

CUserControl g_UserControl;                     // 0x100C2E58

// 0x10001580: the only export (SM_CREATE_PLUGIN_EXPORT).
__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)
{
    if (pInfo->dwReserved == 1)
        return false;
    g_pSMArch = pInfo->pArch;
    g_pfnSMLog = pInfo->pfnLog;
    g_pSMNet = pInfo->pNet;
    // The engine of the plugin's CMassiveMsg (0x10081DD8).
    g_pBSNet = pInfo->pNet->GetNetEngine();
    g_pSMSetting = pInfo->pSetting;
    return g_UserControl.Create(pInfo);
}

// 0x100015D0
CUserControl::CUserControl()
{
}

// 0x10001660
CUserControl::~CUserControl()
{
}

// 0x10001650
CUserControl* CUserControl::GetInstance()
{
    return &g_UserControl;
}

// 0x100016B0
bool CUserControl::Create(sPluginCreateInfo* pInfo)
{
    INITCOMMONCONTROLSEX icc;
    icc.dwSize = sizeof(icc);
    // 0x53F: list view, tree view, bar, tab, up-down, progress, date and cool bar classes.
    icc.dwICC = ICC_LISTVIEW_CLASSES | ICC_TREEVIEW_CLASSES | ICC_BAR_CLASSES |
                ICC_TAB_CLASSES | ICC_UPDOWN_CLASS | ICC_PROGRESS_CLASS | ICC_DATE_CLASSES |
                ICC_COOL_CLASSES;
    InitCommonControlsEx(&icc);
    pInfo->pPlugin = this;
    strcpy_s(pInfo->pszName, MAX_PATH, "UserControl");
    m_Window.Create(pInfo->hPlugin, pInfo->hParent);
    return true;
}

// 0x10001710
void CUserControl::Destroy()
{
    m_Window.ClearUsers();
}

// 0x10001570
HWND CUserControl::GetHWnd()
{
    return m_Window.m_hWnd;
}

// 0x10001720
bool CUserControl::OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive)
{
    return m_Window.OnMsg(pMsg, pMassive);
}
