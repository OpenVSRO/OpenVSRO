#include "Launcher/StdAfx.h"

#include "Launcher/DivisionWindow.h"

#include <stdlib.h>

#include "Launcher/BSClientDlg.h"
#include "Launcher/DivisionInfoButton.h"
#include "Launcher/DivisionManager.h"
#include "Launcher/LauncherConfig.h"
#include "Launcher/MemDC.h"
#include "Launcher/TextStringManager.h"

namespace
{
    // Elements of launcher\refresources.txt.
    enum
    {
        REF_DIVISION_LIST       = 9,
        REF_DIVISION_SCROLLBAR  = 10,
        REF_DIVISION_BUTTONS    = 11,
        REF_DIVISION_NAME       = 2007,
        REF_DIVISION_PING       = 2008,
        REF_DIVISION_CONDITION  = 2009,
        REF_DIVISION_SELECTED   = 2010,
    };

    // The ping timer; every gateway is pinged at each tick.
    enum
    {
        TIMER_PING          = 1,
        TIMER_PING_ELAPSE   = 10000,
    };

    // UDP port the gateways answer the pings on.
    const u_short DIVISION_PING_PORT = 15851;

    // Ping of a division without an answer yet ("N/A").
    const float PING_NO_ANSWER = 100000.0f;

    // The buttons are 24 pixels apart.
    const int BUTTON_STEP = 24;

    const COLORREF TITLE_COLOR = RGB(0xF7, 0xEB, 0xAD);
    const COLORREF HEADER_COLOR = RGB(0xFF, 0x98, 0x4D);
}

CDivisionWindow::CDivisionWindow(CWnd* pParent)
    : CDialog(IDD, pParent)
{
    m_pOldBitmapBack = NULL;
    m_dw98 = 0;
}

BEGIN_MESSAGE_MAP(CDivisionWindow, CDialog)
    ON_WM_ERASEBKGND()
    ON_WM_CLOSE()
    ON_WM_TIMER()
    ON_WM_DESTROY()
    ON_MESSAGE(DIVISION_WM_SELECT, &CDivisionWindow::OnSelect)
    ON_MESSAGE(DIVISION_WM_PING, &CDivisionWindow::OnPing)
END_MESSAGE_MAP()

void CDivisionWindow::SetDivisions(DivisionVector* pDivisions)
{
    m_vecStatus.resize(pDivisions->size(), DIVISION_STATUS());
    m_UdpPing.Open(GetSafeHwnd(), DIVISION_WM_PING);

    // One random gateway per division is pinged; byID and str20 of the entries stay unset.
    DWORD dwIndex = 0;
    for (DivisionVector::iterator it = pDivisions->begin(); it != pDivisions->end();
         ++it, ++dwIndex)
    {
        DIVISION_INFO* pDivision = *it;
        // A division without gateways has nothing to ping.
        if (!pDivision->vecGateways.empty())
        {
            int nGateway = rand() % (int)pDivision->vecGateways.size();
            if (IsValidHost(pDivision->vecGateways.at(nGateway).strAddress))
            {
                const LString& strAddress = pDivision->vecGateways.at(nGateway).strAddress;
                m_UdpPing.AddTarget((WORD)dwIndex,
                                    std::string(strAddress.c_str(), strAddress.size()),
                                    DIVISION_PING_PORT);
            }
        }
        m_vecStatus.at(dwIndex).strName = pDivision->strName.c_str();
        m_vecStatus.at(dwIndex).fPing = PING_NO_ANSWER;
    }

    CreateBackBuffers();
    CreateButtons();
    DrawBackBuffer();
}

bool CDivisionWindow::IsValidHost(LString strHost)
{
    if (inet_addr(strHost.c_str()) != INADDR_NONE)
        return true;
    if (gethostbyname(strHost.c_str()))
        return true;
    return false;
}

void CDivisionWindow::CreateBackBuffers()
{
    ::GetClientRect(m_hWnd, &m_rcClient);
    CDC* pDC = CDC::FromHandle(::GetDC(m_hWnd));
    m_pOldBitmapBack = CreateBufferDC(m_dcBack, pDC->GetSafeHdc(),
                                      m_rcClient.right - m_rcClient.left,
                                      m_rcClient.bottom - m_rcClient.top);

    // The previous bitmap of the background DC is not kept.
    const char* pszBg;
    if (g_byBackgroundType == 0)
        pszBg = "\\Launcher\\bg_division_1.dat";
    else if (g_byBackgroundType == 1)
        pszBg = "\\Launcher\\bg_division_2.dat";
    else
        pszBg = "\\Launcher\\bg_division_3.dat";
    CreateImageDC(m_dcBg, pDC->m_hDC, pszBg);

    ::ReleaseDC(m_hWnd, pDC->m_hDC);
}

void CDivisionWindow::DrawBackBuffer()
{
    // The list's rectangle is fetched and not used.
    GetRefRect(REF_DIVISION_LIST);

    int nWidth = m_rcClient.right - m_rcClient.left;
    int nHeight = m_rcClient.bottom - m_rcClient.top;
    PatBlt(m_dcBack.m_hDC, 0, 0, nWidth, nHeight, WHITENESS);
    BitBlt(m_dcBack.m_hDC, 0, 0, nWidth, nHeight, m_dcBg.GetSafeHdc(), 0, 0, SRCCOPY);

    HFONT hFont = CreateFontA(12, 6, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0,
                              0, 0, VARIABLE_PITCH, "");
    LString strName = g_TextStringManager.GetText("UILM_STT_DIVISION_NAME");
    LString strPing = g_TextStringManager.GetText("UILM_STT_DIVISION_PING");
    LString strCondition = g_TextStringManager.GetText("UILM_STT_DIVISION_CONDITION");
    LString strSelected = g_TextStringManager.GetText("UILM_STT_DIVISION_SELECTED");
    LString strList = g_TextStringManager.GetText("UILM_STT_DIVISION_LIST");

    m_dcBack.SetBkMode(TRANSPARENT);
    HGDIOBJ hOldFont = hFont ? SelectObject(m_dcBack.m_hDC, hFont) : NULL;

    // The window title with a black shadow one pixel to the lower right.
    RECT rcTitle = { 12, 6, 120, 20 };
    RECT rcShadow = { 13, 7, 121, 21 };
    m_dcBack.SetTextColor(RGB(0, 0, 0));
    m_dcBack.DrawText(CString(strList.c_str()), &rcShadow, 0);
    m_dcBack.SetTextColor(TITLE_COLOR);
    m_dcBack.DrawText(CString(strList.c_str()), &rcTitle, 0);

    // Column headers
    m_dcBack.SetTextColor(HEADER_COLOR);
    REF_RECT ref = GetRefRect(REF_DIVISION_NAME);
    RECT rc = { ref.nX, ref.nY, ref.nX + ref.nWidth, ref.nY + ref.nHeight };
    m_dcBack.DrawText(CString(strName.c_str()), &rc, 0);
    ref = GetRefRect(REF_DIVISION_PING);
    SetRect(&rc, ref.nX, ref.nY, ref.nX + ref.nWidth, ref.nY + ref.nHeight);
    m_dcBack.DrawText(CString(strPing.c_str()), &rc, 0);
    ref = GetRefRect(REF_DIVISION_CONDITION);
    SetRect(&rc, ref.nX, ref.nY, ref.nX + ref.nWidth, ref.nY + ref.nHeight);
    m_dcBack.DrawText(CString(strCondition.c_str()), &rc, 0);

    if (hOldFont)
        SelectObject(m_dcBack.m_hDC, hOldFont);
    DeleteObject(hFont);

    // The selection hint in the normal weight.
    hFont = CreateFontA(12, 6, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, 0,
                        VARIABLE_PITCH, "");
    hOldFont = hFont ? SelectObject(m_dcBack.m_hDC, hFont) : NULL;
    m_dcBack.SetTextColor(TITLE_COLOR);
    ref = GetRefRect(REF_DIVISION_SELECTED);
    SetRect(&rc, ref.nX, ref.nY, ref.nX + ref.nWidth, ref.nY + ref.nHeight);
    m_dcBack.DrawText(CString(strSelected.c_str()), &rc, 0);
    if (hOldFont)
        SelectObject(m_dcBack.m_hDC, hOldFont);
    DeleteObject(hFont);
}

BOOL CDivisionWindow::Redraw()
{
    DrawBackBuffer();
    return ::InvalidateRect(m_hWnd, NULL, TRUE);
}

BOOL CDivisionWindow::KillPingTimer()
{
    return ::KillTimer(m_hWnd, TIMER_PING);
}

void CDivisionWindow::CreateButtons()
{
    REF_RECT ref = GetRefRect(REF_DIVISION_BUTTONS);
    CRect rc(ref.nX, ref.nY, ref.nX + ref.nWidth, ref.nY + ref.nHeight);

    BYTE byIndex = 0;
    for (DivisionStatusVector::iterator it = m_vecStatus.begin(); it != m_vecStatus.end();
         ++it, ++byIndex)
    {
        CDivisionInfoButton* pButton = new CDivisionInfoButton(byIndex, &*it);
        pButton->Create(NULL, WS_CHILD | WS_VISIBLE | BS_BITMAP | BS_OWNERDRAW, rc, this, 0);
        m_vecButtons.push_back(pButton);
        rc.top += BUTTON_STEP;
        rc.bottom += BUTTON_STEP;
    }

    CreateScrollBar();
}

BOOL CDivisionWindow::CreateScrollBar()
{
    REF_RECT ref = GetRefRect(REF_DIVISION_SCROLLBAR);
    m_ScrollBar.CreateBar(this, IDC_DIVISION_SCROLLBAR, ref.nX, ref.nY,
                          "\\Launcher\\scroll_up.dat", "\\Launcher\\scroll_move.dat",
                          "\\Launcher\\scroll_down.dat", "\\Launcher\\scroll_back_02.dat");
    return m_ScrollBar.ShowWindow(SW_HIDE);
}

BOOL CDivisionWindow::OnEraseBkgnd(CDC* pDC)
{
    BitBlt(pDC->m_hDC, 0, 0, m_rcClient.right - m_rcClient.left,
           m_rcClient.bottom - m_rcClient.top, m_dcBack.GetSafeHdc(), 0, 0, SRCCOPY);
    return TRUE;
}

void CDivisionWindow::OnClose()
{
    CDialog::OnClose();
}

void CDivisionWindow::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent == TIMER_PING)
        m_UdpPing.PingTarget(UDPPING_ID_ANY);
    CDialog::OnTimer(nIDEvent);
}

void CDivisionWindow::OnDestroy()
{
    CDialog::OnDestroy();
    m_UdpPing.Close();
    for (DivisionButtonVector::iterator it = m_vecButtons.begin(); it != m_vecButtons.end();
         ++it)
    {
        CDivisionInfoButton* pButton = *it;
        ::SendMessageA(pButton->m_hWnd, WM_CLOSE, 0, 0);
        delete pButton;
    }
    m_vecButtons.erase(m_vecButtons.begin(), m_vecButtons.end());
    DeleteMemDC(m_dcBack);
    DeleteMemDC(m_dcBg);
}

// wParam: index of the clicked button.
LRESULT CDivisionWindow::OnSelect(WPARAM wParam, LPARAM)
{
    if ((size_t)g_byDivision < m_vecButtons.size())
    {
        CDivisionInfoButton* pOld = m_vecButtons.at(g_byDivision);
        ::SendMessageA(pOld ? pOld->m_hWnd : NULL, DIVISION_WM_DESELECT, 0, 0);
    }
    g_byDivision = (BYTE)wParam;
    CDivisionInfoButton* pNew = m_vecButtons.at(g_byDivision);
    ::SendMessageA(pNew ? pNew->m_hWnd : NULL, DIVISION_WM_SELECT, 0, 0);

    CDivisionManager::GetInstance()->SelectDivision();
    return 0;
}

LRESULT CDivisionWindow::OnPing(WPARAM wParam, LPARAM lParam)
{
    WORD wIndex = LOWORD(wParam);
    DIVISION_STATUS& status = m_vecStatus.at(wIndex);
    if (HIWORD(wParam) == 0)
        status.fPing = (float)(int)lParam;
    else
        status.fPing = PING_NO_ANSWER;

    CDivisionInfoButton* pButton = m_vecButtons.at(wIndex);
    ::SendMessageA(pButton ? pButton->m_hWnd : NULL, DIVISION_WM_REDRAW, 0, 0);
    return 0;
}
