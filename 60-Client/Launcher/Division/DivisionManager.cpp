#include "Launcher/StdAfx.h"

#include "DivisionManager.h"

#include "Launcher/BSClientDlg.h"
#include "DivisionWindow.h"
#include "Launcher/LauncherConfig.h"
#include "Launcher/Controls/MemDC.h"

namespace
{
    // Element of launcher\refresources.txt.
    enum { REF_DIVISION_WINDOW = 9 };

    // The window's ping timer (CDivisionWindow::OnTimer).
    enum
    {
        TIMER_PING          = 1,
        TIMER_PING_ELAPSE   = 10000,
    };
}

CDivisionManager g_DivisionManager;

CDivisionManager::CDivisionManager()
{
    m_pParent = NULL;
    m_pWindow = NULL;
    m_pDivisions = NULL;
}

CDivisionManager::~CDivisionManager()
{
    Release();
}

void CDivisionManager::Create(CWnd* pParent, DivisionVector* pDivisions)
{
    m_pParent = pParent;
    m_pDivisions = pDivisions;
    REF_RECT ref = GetRefRect(REF_DIVISION_WINDOW);
    m_pWindow = new CDivisionWindow(NULL);
    m_pWindow->Create(CDivisionWindow::IDD, m_pParent);
    m_pWindow->MoveWindow(ref.nX, ref.nY, ref.nWidth, ref.nHeight, TRUE);
    m_pWindow->SetDivisions(pDivisions);
    m_pWindow->ShowWindow(SW_HIDE);
}

void CDivisionManager::Release()
{
    m_pParent = NULL;
    if (m_pWindow)
    {
        ::SendMessageA(m_pWindow->m_hWnd, WM_DESTROY, 0, 0);
        DeleteWindowObject(m_pWindow);
    }
}

void CDivisionManager::Show()
{
    if (!m_pParent || !m_pWindow || !m_pDivisions)
        return;
    if (m_pDivisions->size() != 1)
    {
        m_pWindow->ShowWindow(SW_SHOW);
        m_pWindow->m_UdpPing.PingTarget(UDPPING_ID_ANY);
        ::SetTimer(m_pWindow->m_hWnd, TIMER_PING, TIMER_PING_ELAPSE, NULL);
    }
}

void CDivisionManager::Hide()
{
    if (m_pParent && m_pWindow && ::IsWindowVisible(m_pWindow->m_hWnd))
        m_pWindow->KillPingTimer();
}

void CDivisionManager::SelectDivision()
{
    if (!m_pParent || !m_pWindow || !::IsWindowVisible(m_pWindow->m_hWnd))
        return;
    m_pWindow->KillPingTimer();
    m_pWindow->Redraw();
    SaveDivision();
    ::PostMessageA(m_pParent ? m_pParent->m_hWnd : NULL, LAUNCHER_WM_DIVISION_SELECTED, 0, 0);
}

void CDivisionManager::SaveDivision()
{
    LString strKey = GetJoymaxRegistryKey();
    HKEY hKey;
    DWORD dwDisposition;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, strKey.c_str(), 0, KEY_ALL_ACCESS, &hKey) == ERROR_SUCCESS
        || RegCreateKeyExA(HKEY_LOCAL_MACHINE, strKey.c_str(), 0, NULL, 0, KEY_ALL_ACCESS, NULL,
                           &hKey, &dwDisposition) == ERROR_SUCCESS)
    {
        DWORD dwDivision = g_byDivision;
        RegSetValueExA(hKey, "Division", 0, REG_DWORD, (const BYTE*)&dwDivision, 4);
        RegCloseKey(hKey);
    }
}
