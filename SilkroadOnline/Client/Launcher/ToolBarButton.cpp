#include "Launcher/StdAfx.h"

#include "Launcher/ToolBarButton.h"

#include <string.h>

#include "Launcher/BSClientDlg.h"
#include "Launcher/LauncherConfig.h"
#include "Launcher/MemDC.h"
#include "Launcher/TextStringManager.h"
#include "Launcher/ToolBarManager.h"

namespace
{
    // Element of launcher\refresources.txt: the first row of the background (its height is the
    // row step).
    enum { REF_TOOLBAR = 12 };

    // 0x4b455c: texts of the buttons by index. "Make Silkroad the start page" (code page 949).
    const char* TOOLBAR_TEXTS[] =
    {
        "\xBD\xC7\xC5\xA9\xB7\xCE\xB5\xE5\xB8\xA6 \xBD\xC3\xC0\xDB\xC6\xE4\xC0\xCC\xC1\xF6\xB7\xCE",
    };

    const COLORREF TEXT_COLOR_0 = RGB(0xE6, 0xFF, 0x82);   // buttons 0 and 1
    const COLORREF TEXT_COLOR_2 = RGB(0xAD, 0xFF, 0x82);   // button 2
}

CToolBarButton::CToolBarButton(BYTE byIndex)
{
    m_byIndex = byIndex;
    m_bHover = FALSE;
    m_bTracking = FALSE;
}

BEGIN_MESSAGE_MAP(CToolBarButton, CButton)
    ON_WM_MOUSEMOVE()
    ON_MESSAGE(WM_MOUSELEAVE, &CToolBarButton::OnMouseLeave)
    ON_MESSAGE(WM_MOUSEHOVER, &CToolBarButton::OnMouseHover)
    ON_CONTROL_REFLECT(BN_CLICKED, &CToolBarButton::OnBnClicked)
    ON_WM_CREATE()
    ON_WM_CLOSE()
    ON_WM_SETCURSOR()
END_MESSAGE_MAP()

void CToolBarButton::PreSubclassWindow()
{
    SetHandCursor(m_hWnd, BM_SETIMAGE, m_hCursor);
}

void CToolBarButton::CreateBackBuffers()
{
    ::GetClientRect(m_hWnd, &m_rcClient);
    CDC* pDC = CDC::FromHandle(::GetDC(m_hWnd));
    m_pOldBitmapBack = CreateBufferDC(m_dcBack, pDC->GetSafeHdc(),
                                      m_rcClient.right - m_rcClient.left,
                                      m_rcClient.bottom - m_rcClient.top);

    // The previous bitmap of the background DC is not kept.
    CreateImageDC(m_dcBg, pDC->m_hDC, g_byBackgroundType ? "\\Launcher_Europe\\bg_5.dat"
                                                         : "\\Launcher_Europe\\bg_4.dat");

    LString strFace = g_TextStringManager.GetText("UIC_STT_FONTNAME");
    m_hFont = CreateFontA(12, 6, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0,
                          0, VARIABLE_PITCH, strFace.c_str());
    m_hFontHover = CreateFontA(12, 6, 0, 0, FW_SEMIBOLD, FALSE, TRUE, FALSE, DEFAULT_CHARSET, 0,
                               0, 0, VARIABLE_PITCH, strFace.c_str());
    m_hOldFont = NULL;
    ::ReleaseDC(m_hWnd, pDC->m_hDC);
}

BOOL CToolBarButton::DrawBackground()
{
    REF_RECT ref = GetRefRect(REF_TOOLBAR);
    int nWidth = m_rcClient.right - m_rcClient.left;
    int nHeight = m_rcClient.bottom - m_rcClient.top;
    PatBlt(m_dcBack.m_hDC, 0, 0, nWidth, nHeight, BLACKNESS);
    return BitBlt(m_dcBack.m_hDC, 0, 0, nWidth, nHeight, m_dcBg.GetSafeHdc(), ref.nX,
                  ref.nY + ref.nHeight * m_byIndex, SRCCOPY);
}

void CToolBarButton::DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct)
{
    HDC hDC = lpDrawItemStruct->hDC;
    if (m_bHover == TRUE)
        m_hOldFont = SelectObject(hDC, m_hFontHover);
    else
        m_hOldFont = SelectObject(hDC, m_hFont);
    SetBkMode(hDC, TRANSPARENT);
    BitBlt(hDC, 0, 0, m_rcClient.right - m_rcClient.left, m_rcClient.bottom - m_rcClient.top,
           m_dcBack.m_hDC, 0, 0, SRCCOPY);

    // The text with a black shadow 3 pixels to the right and 2 down.
    LString strText = TOOLBAR_TEXTS[m_byIndex];
    SetTextColor(hDC, RGB(0, 0, 0));
    RECT rc;
    rc.left = m_rcClient.left + 3;
    rc.top = m_rcClient.top + 2;
    rc.right = m_rcClient.right + 3;
    rc.bottom = m_rcClient.bottom + 2;
    DrawTextA(hDC, strText.c_str(), (int)strText.size(), &rc, DT_RIGHT);
    if (m_byIndex <= 1)
        SetTextColor(hDC, TEXT_COLOR_0);
    else if (m_byIndex == 2)
        SetTextColor(hDC, TEXT_COLOR_2);
    DrawTextA(hDC, strText.c_str(), (int)strText.size(), &m_rcClient, DT_RIGHT);
    SelectObject(hDC, m_hOldFont);
}

void CToolBarButton::OnMouseMove(UINT nFlags, CPoint point)
{
    TrackMouseHover(m_hWnd, m_bTracking);
    CButton::OnMouseMove(nFlags, point);
}

LRESULT CToolBarButton::OnMouseLeave(WPARAM, LPARAM)
{
    m_bTracking = FALSE;
    m_bHover = FALSE;
    ::InvalidateRect(m_hWnd, NULL, TRUE);
    return 0;
}

// 0x452b00, the same function as CDivisionInfoButton::OnSelect.
LRESULT CToolBarButton::OnMouseHover(WPARAM, LPARAM)
{
    return SetStateAndRedraw(m_hWnd, m_bHover);
}

void CToolBarButton::OnBnClicked()
{
    CToolBarManager::GetInstance()->OnButtonClicked(m_byIndex);
}

int CToolBarButton::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CButton::OnCreate(lpCreateStruct) == -1)
        return -1;
    CreateBackBuffers();
    DrawBackground();
    return 0;
}

void CToolBarButton::OnClose()
{
    DeleteMemDC(m_dcBack);
    DeleteMemDC(m_dcBg);
    DeleteObject(m_hFont);
    DeleteObject(m_hFontHover);
    CButton::OnClose();
}

BOOL CToolBarButton::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
    if (!m_hCursor)
        return CButton::OnSetCursor(pWnd, nHitTest, message);
    ::SetCursor(m_hCursor);
    return TRUE;
}
