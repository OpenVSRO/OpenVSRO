#include "Launcher/StdAfx.h"

#include "DlgHoverButton.h"

#include <string.h>

#include "Launcher/ImageResource.h"
#include "MemDC.h"

CDlgHoverButton::CDlgHoverButton()
{
    m_bHover = FALSE;
    m_bTracking = FALSE;
    m_wWidth = 0;
    m_wHeight = 0;
    m_posNormal.x = 0;
    // The original clears only the low byte of the normal state's y.
    reinterpret_cast<BYTE&>(m_posNormal.y) = 0;
}

BEGIN_MESSAGE_MAP(CDlgHoverButton, CButton)
    ON_WM_CREATE()
    ON_WM_MOUSEMOVE()
    ON_WM_SETCURSOR()
    ON_MESSAGE(WM_MOUSELEAVE, &CDlgHoverButton::OnMouseLeave)
    ON_MESSAGE(WM_MOUSEHOVER, &CDlgHoverButton::OnMouseHover)
END_MESSAGE_MAP()

// BUG(LD-121): with nRows the row is counted from the bottom edge (y = height - nRow * row
// height), so row 0 lies below the image. The launcher only passes nRows 0.
void CDlgHoverButton::LoadButtonImage(const char* pszImage, int nRow, UINT nRows, BYTE byFlags)
{
    m_byFlags = byFlags;
    GetImageBitmap(pszImage, &m_bmpImage);
    GetObjectA(m_bmpImage.m_hObject, sizeof(BITMAP), &m_bm);

    BYTE bHover = m_byFlags & IMAGE_HOVER;
    int nStates = bHover ? 2 : 1;
    BYTE bPressed = m_byFlags & IMAGE_PRESSED;
    if (bPressed)
        ++nStates;

    WORD y = 0;
    if (nRows)
    {
        UINT nRowHeight = m_bm.bmHeight / nRows;
        y = (WORD)(m_bm.bmHeight - nRow * nRowHeight);
        m_wHeight = (WORD)nRowHeight;
    }
    else
    {
        m_wHeight = (WORD)m_bm.bmHeight;
    }
    m_wWidth = (WORD)(m_bm.bmWidth / nStates);

    int x = m_wWidth;
    m_posNormal.x = 0;
    m_posNormal.y = y;
    if (bHover)
    {
        m_posHover.x = (WORD)x;
        m_posHover.y = y;
        x = 2 * x;
    }
    if (bPressed)
    {
        m_posPressed.x = (WORD)x;
        m_posPressed.y = y;
    }
}

void CDlgHoverButton::PreSubclassWindow()
{
    SetWinHelpHandCursor(m_hWnd, BM_SETIMAGE, m_hCursor, MAX_PATH);
}

void CDlgHoverButton::DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct)
{
    CDC* pDC = CDC::FromHandle(lpDrawItemStruct->hDC);
    pDC->SetBkMode(TRANSPARENT);
    ::GetClientRect(m_hWnd, &m_rcClient);

    CDC dcImage;
    dcImage.Attach(CreateCompatibleDC(pDC ? pDC->m_hDC : NULL));
    dcImage.SetBkMode(TRANSPARENT);
    CBitmap* pOld = dcImage.SelectObject(&m_bmpImage);

    const STATE_POS* pPos;
    if ((lpDrawItemStruct->itemState & ODS_SELECTED) && (m_byFlags & IMAGE_PRESSED))
        pPos = &m_posPressed;
    else if (m_bHover == TRUE && (m_byFlags & IMAGE_HOVER))
        pPos = &m_posHover;
    else
        pPos = &m_posNormal;
    BitBlt(pDC->m_hDC, 0, 0, m_rcClient.right, m_rcClient.bottom, dcImage.m_hDC, pPos->x,
           pPos->y, SRCCOPY);

    if (m_byFlags & DRAW_TEXT)
    {
        TEXTMETRICA tm;
        GetTextMetricsA(pDC->m_hDC, &tm);
        int nTop = (m_rcClient.bottom - tm.tmHeight) / 2;
        RECT rc;
        rc.left = m_rcClient.left;
        rc.top = nTop + m_rcClient.top;
        rc.right = m_rcClient.right;
        rc.bottom = nTop + tm.tmHeight;
        int nLength = (int)strlen(m_strText.GetBuffer(0));
        DrawTextA(pDC->m_hDC, m_strText.GetBuffer(0), nLength, &rc, DT_CENTER);
    }

    dcImage.SelectObject(pOld);
}

int CDlgHoverButton::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    return CButton::OnCreate(lpCreateStruct);
}

void CDlgHoverButton::OnMouseMove(UINT nFlags, CPoint point)
{
    TrackMouseHover(m_hWnd, m_bTracking);
    CButton::OnMouseMove(nFlags, point);
}

BOOL CDlgHoverButton::OnSetCursor(CWnd*, UINT, UINT)
{
    ::SetCursor(m_hCursor);
    return TRUE;
}

LRESULT CDlgHoverButton::OnMouseLeave(WPARAM, LPARAM)
{
    m_bTracking = FALSE;
    m_bHover = FALSE;
    ::InvalidateRect(m_hWnd, NULL, FALSE);
    return 0;
}

LRESULT CDlgHoverButton::OnMouseHover(WPARAM, LPARAM)
{
    m_bHover = TRUE;
    ::InvalidateRect(m_hWnd, NULL, FALSE);
    return 0;
}
