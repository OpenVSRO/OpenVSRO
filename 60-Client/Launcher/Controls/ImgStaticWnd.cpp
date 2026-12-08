#include "Launcher/StdAfx.h"

#include "ImgStaticWnd.h"

#include "Launcher/BSClientDlg.h"
#include "Launcher/TextStringManager.h"

namespace
{
    const COLORREF TEXT_COLOR           = RGB(255, 235, 180);
    const COLORREF TEXT_COLOR_SELECTED  = RGB(255, 255, 255);
}

CImgStaticWnd::CImgStaticWnd()
{
    m_byID = 0;
    m_byD1 = 0;
    m_hCursor = NULL;
    m_byState = 0;
    m_bHover = 0;
    m_bImageOnly = 0;
}

BEGIN_MESSAGE_MAP(CImgStaticWnd, CStatic)
    ON_WM_CREATE()
    ON_WM_MOUSEMOVE()
    ON_WM_SETCURSOR()
    ON_CONTROL_REFLECT(STN_CLICKED, &CImgStaticWnd::OnStnClicked)
    ON_WM_PAINT()
    ON_WM_CTLCOLOR_REFLECT()
    ON_WM_CLOSE()
    ON_MESSAGE(IMGSTATIC_WM_SETSTATE, &CImgStaticWnd::OnSetState)
END_MESSAGE_MAP()

BOOL CImgStaticWnd::SetImages(BYTE byID, BYTE byD1, const char* pszNormal, const char* pszHover,
                              const char* pszSelected)
{
    m_byD1 = byD1;
    m_byID = byID;
    return LoadImages(pszNormal, pszHover, pszSelected);
}

void CImgStaticWnd::ReleaseImages()
{
    OnClose();
}

void CImgStaticWnd::PreSubclassWindow()
{
    ::SetWindowLongA(GetSafeHwnd(), GWL_STYLE, GetStyle() | SS_NOTIFY);
    char szText[MAX_PATH];
    GetWindowText(szText, MAX_PATH);
    SetWinHelpHandCursor(m_hWnd, STM_SETIMAGE, m_hCursor, 2 * MAX_PATH);
    CStatic::PreSubclassWindow();
    ::SendMessageA(m_hWnd, STM_SETIMAGE, IMAGE_CURSOR, (LPARAM)m_hCursor);
}

BOOL CImgStaticWnd::OnNotify(WPARAM wParam, LPARAM lParam, LRESULT* pResult)
{
    return CStatic::OnNotify(wParam, lParam, pResult);
}

BOOL CImgStaticWnd::PreTranslateMessage(MSG* pMsg)
{
    return CStatic::PreTranslateMessage(pMsg);
}

BOOL CImgStaticWnd::CalcRects()
{
    ::GetClientRect(m_hWnd, &m_rcClient);
    int nWidth = m_rcClient.right - m_rcClient.left;
    int nHeight = m_rcClient.bottom - m_rcClient.top;
    POINT pt;
    pt.x = m_rcClient.left;
    pt.y = m_rcClient.top;
    ClientToScreen(&pt);

    RECT rcParent;
    ::GetClientRect(CWnd::FromHandle(::GetParent(m_hWnd))->m_hWnd, &rcParent);
    CWnd::FromHandle(::GetParent(m_hWnd))->ClientToScreen((LPPOINT)&rcParent);
    return SetRect(&m_rcInParent, pt.x - rcParent.left, pt.y - rcParent.top,
                   pt.x - rcParent.left + nWidth, pt.y - rcParent.top + nHeight);
}

// BUG(LD-100): the back buffer and the images are deleted while selected (MemDC.h).
// BUG(LD-126): the two fonts are never deleted.
BOOL CImgStaticWnd::LoadImages(const char* pszNormal, const char* pszHover,
                               const char* pszSelected)
{
    CalcRects();
    CDC* pDC = CDC::FromHandle(::GetDC(m_hWnd));
    HDC hDC = pDC->GetSafeHdc();
    m_back.CreateBuffer(hDC, m_rcClient.right - m_rcClient.left,
                        m_rcClient.bottom - m_rcClient.top);
    BOOL bNormal = m_normal.CreateImage(hDC, pszNormal);
    BOOL bHover = m_hover.CreateImage(hDC, pszHover);
    BOOL bSelected = m_selected.CreateImage(hDC, pszSelected);

    LString strFace = g_TextStringManager.GetText("UIC_STT_FONTNAME");
    m_hFontBold = CreateFontA(12, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0,
                              0, VARIABLE_PITCH, strFace.c_str());
    m_hFontNormal = CreateFontA(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0,
                                0, 0, VARIABLE_PITCH, strFace.c_str());
    ::ReleaseDC(m_hWnd, pDC->m_hDC);
    return bNormal && bHover && bSelected;
}

int CImgStaticWnd::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    return CStatic::OnCreate(lpCreateStruct);
}

void CImgStaticWnd::OnMouseMove(UINT nFlags, CPoint point)
{
    CStatic::OnMouseMove(nFlags, point);
    if (m_bHover == TRUE)
    {
        if (!PtInRect(&m_rcClient, point))
        {
            m_bHover = FALSE;
            ReleaseCapture();
            ::RedrawWindow(m_hWnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
        }
    }
    else
    {
        m_bHover = TRUE;
        ::RedrawWindow(m_hWnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
        CWnd::FromHandle(::SetCapture(m_hWnd));
    }
}

BOOL CImgStaticWnd::OnSetCursor(CWnd*, UINT, UINT)
{
    ::SetCursor(m_hCursor);
    return TRUE;
}

void CImgStaticWnd::OnStnClicked()
{
    CWnd* pParent = CWnd::FromHandle(::GetParent(m_hWnd));
    ::SendMessageA(pParent->m_hWnd, LAUNCHER_WM_SHOW_ARTICLE, m_byID, 0);
    ::InvalidateRect(m_hWnd, NULL, TRUE);
}

void CImgStaticWnd::OnPaint()
{
    CPaintDC dc(this);
    int nWidth = m_rcClient.right - m_rcClient.left;
    int nHeight = m_rcClient.bottom - m_rcClient.top;

    if (m_bImageOnly)
    {
        BitBlt(dc.m_hDC, 0, 0, nWidth, nHeight, m_normal.dc.GetSafeHdc(), 0, 0, SRCCOPY);
        return;
    }

    // Nothing is drawn without a window text.
    PatBlt(m_back.dc.m_hDC, 0, 0, nWidth, nHeight, WHITENESS);
    m_back.dc.SetBkMode(TRANSPARENT);
    CString strText;
    GetWindowText(strText);
    if (strText.GetLength() == 0)
        return;

    CRect rcText(m_rcClient.left + 14, m_rcClient.top + 1, m_rcClient.right, m_rcClient.bottom);
    HGDIOBJ hOldFont = NULL;
    if (m_byState == 2)
    {
        m_back.dc.SetTextColor(TEXT_COLOR_SELECTED);
        if (m_hFontBold)
            hOldFont = ::SelectObject(m_back.dc.m_hDC, m_hFontBold);
        BitBlt(m_back.dc.m_hDC, 0, 0, m_rcClient.right - m_rcClient.left,
               m_rcClient.bottom - m_rcClient.top, m_selected.dc.GetSafeHdc(), 0, 0, SRCCOPY);
    }
    else
    {
        m_back.dc.SetTextColor(TEXT_COLOR);
        if (m_hFontNormal)
            hOldFont = ::SelectObject(m_back.dc.m_hDC, m_hFontNormal);
        if (m_bHover == TRUE)
        {
            m_back.dc.BitBlt(0, 0, m_rcClient.right - m_rcClient.left,
                             m_rcClient.bottom - m_rcClient.top, &m_hover.dc, 0, 0, SRCCOPY);
        }
        else
        {
            m_back.dc.BitBlt(0, 0, m_rcClient.right - m_rcClient.left,
                             m_rcClient.bottom - m_rcClient.top, &m_normal.dc, m_rcInParent.left,
                             m_rcInParent.top, SRCCOPY);
        }
    }
    m_back.dc.DrawText(strText, strText.GetLength(), &rcText,
                       DT_VCENTER | DT_WORDBREAK | DT_SINGLELINE);
    if (hOldFont)
        ::SelectObject(m_back.dc.m_hDC, hOldFont);
    BitBlt(dc.m_hDC, 0, 0, m_rcClient.right - m_rcClient.left,
           m_rcClient.bottom - m_rcClient.top, m_back.dc.GetSafeHdc(), 0, 0, SRCCOPY);
}

HBRUSH CImgStaticWnd::CtlColor(CDC*, UINT)
{
    return (HBRUSH)GetStockObject(NULL_BRUSH);
}

// BUG(LD-125): the second DeleteDC is again the back buffer's instead of the normal image's;
// the image DCs keep their bitmaps until the destructor deletes them.
void CImgStaticWnd::OnClose()
{
    if (m_back.pOldBitmap)
    {
        m_back.dc.SelectObject(m_back.pOldBitmap);
        m_back.dc.DeleteDC();
    }
    if (m_normal.pOldBitmap)
    {
        m_normal.dc.SelectObject(m_normal.pOldBitmap);
        m_back.dc.DeleteDC();
    }
    CStatic::OnClose();
}

LRESULT CImgStaticWnd::OnSetState(WPARAM wParam, LPARAM)
{
    m_byState = (BYTE)wParam;
    ::InvalidateRect(m_hWnd, NULL, TRUE);
    return 0;
}
