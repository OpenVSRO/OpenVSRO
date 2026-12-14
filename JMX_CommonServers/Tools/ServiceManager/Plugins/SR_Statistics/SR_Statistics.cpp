#include "SR_Statistics.h"

#include <string.h>
#include "Common/Framework/MassiveMsg.h"

ISMServerArchitecture* g_pSMArch;   // 0x100A915C
ISMNet* g_pSMNet;                   // 0x100A9160
static sSMCSetting* g_pSetting;     // 0x100A916C
static CSR_Statistics g_Plugin;     // 0x100EA1F0

// 0x10001010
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

// 0x100010C0
bool CSR_Statistics::Create(sPluginCreateInfo* pInfo)
{
    pInfo->pPlugin = this;
    strcpy_s(pInfo->pszName, MAX_PATH, "SR_Statistics");
    // A dialog that fails to create (no window is left) fails CreatePlugin (the original reports
    // success).
    return m_Window.Create(pInfo->hPlugin);
}

// 0x10001000
HWND CSR_Statistics::GetHWnd()
{
    return m_Window.m_hWnd;
}

// 0x10001110
bool CSR_Statistics::OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive)
{
    return m_Window.OnMsg(pMsg, pMassive);
}

// 0x100010B0
CSR_Statistics::~CSR_Statistics()
{
}

// 0x10001100
void CSR_Statistics::Destroy()
{
    m_Window.ReleaseReferenceData();
}
