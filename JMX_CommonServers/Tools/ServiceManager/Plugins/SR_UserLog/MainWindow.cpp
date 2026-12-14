#include "SR_UserLog.h"

#include <stdexcept>
#include "Tools/ServiceManager/Framework/WindowClass.h"

using namespace ServerFramework;

// 0x10021C20
CMainWindow::~CMainWindow()
{
}

// 0x10021CC0
bool CMainWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    if (!SMC_RegisterWindowClass(hInstance, LoadCursorA(NULL, IDC_ARROW), "SR_UserLog",
                                 (HBRUSH)(COLOR_BTNFACE + 1)))
        return false;

    RECT rect = {0, 0, 10, 10};
    if (!CreateWin32Window(0, "SR_UserLog", "SR_UserLog", WS_CHILD | WS_VISIBLE,
                           hParent, hInstance, rect, NULL))
        return false;

    InsertMsgHandler(WM_SIZE, &CMainWindow::OnSize);
    InsertMsgHandler(WM_ERASEBKGND, &CMainWindow::OnErase);
    if (!m_Tabs.Create(m_hWnd, hInstance))
        return false;

    m_Tabs.m_clrNormal = GetSysColor(COLOR_BTNFACE);
    if (!m_SMLog.Create(hInstance, m_Tabs.m_hWnd) || !m_GameLog.Create(hInstance, m_Tabs.m_hWnd))
        return false;
    m_Tabs.AddTab("ServiceManager", m_SMLog.m_hWnd);

    const CertDivisionList* pDivisions = g_pSMArch->GetDivisionList();
    // An empty division list gives an empty name (the binary's front() throws).
    char szName[MAX_PATH];
    sprintf_s(szName, _countof(szName), "Silkroad Online - %s",
              pDivisions->empty() ? "" : pDivisions->front()->szName);
    m_Tabs.AddTab(szName, m_GameLog.m_hWnd);

    if (!m_SiegeLog.Create(hInstance, m_Tabs.m_hWnd))
        return false;
    m_Tabs.AddTab("Siege Log", m_SiegeLog.m_hWnd);

    if (!m_ServerEventLog.Create(hInstance, m_Tabs.m_hWnd))
        return false;
    m_Tabs.AddTab("ServerEvent Log", m_ServerEventLog.m_hWnd);
    Show(SW_SHOW);
    Update();
    return true;
}

// 0x10021E90
bool CMainWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    return m_SMLog.OnMsg(pMsg, pMassive) || m_GameLog.OnMsg(pMsg, pMassive) || m_SiegeLog.OnMsg(pMsg, pMassive)
        || m_ServerEventLog.OnMsg(pMsg, pMassive);
}

// 0x10021EE0
LRESULT CMainWindow::OnSize(WPARAM, LPARAM)
{
    RECT rect;
    GetClientRect(&rect);
    MoveWindow(m_Tabs.m_hWnd, 0, 0, rect.right, rect.bottom, FALSE);
    return 0;
}

// 0x10021F30
LRESULT CMainWindow::OnErase(WPARAM, LPARAM)
{
    return 1;
}
