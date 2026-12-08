#include "Launcher/StdAfx.h"

#include "ImgScrollBar.h"

#include "Launcher/ImageResource.h"

namespace
{
    enum
    {
        REPEAT_TIME     = 50,       // ms between the steps while a button is held
        HOVER_TIME      = 100,      // ms between the hover checks
    };
}

CImgScrollBar::CImgScrollBar()
{
    m_pOldFocus = NULL;
    m_byUpState = 0;
    m_byThumbState = 0;
    m_byDownState = 0;
}

BEGIN_MESSAGE_MAP(CImgScrollBar, CWnd)
    ON_WM_PAINT()
    ON_WM_DESTROY()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_MOUSEMOVE()
    ON_WM_SETFOCUS()
    ON_WM_TIMER()
END_MESSAGE_MAP()

BOOL CImgScrollBar::CreateBar(CWnd* pParent, UINT nID, int x, int y, const char* pszUp,
                              const char* pszThumb, const char* pszDown, const char* pszBack)
{
    // The arrows hold three states side by side.
    const char* const apszImages[PART_COUNT] = { pszUp, pszThumb, pszDown, pszBack };
    const int anFrames[PART_COUNT] = { 3, 1, 3, 1 };
    for (int i = 0; i < PART_COUNT; ++i)
    {
        BITMAP bm;
        GetImageBitmap(apszImages[i], &m_aBitmaps[i]);
        GetObjectA(m_aBitmaps[i].m_hObject, sizeof(BITMAP), &bm);
        m_anWidth[i] = bm.bmWidth / anFrames[i];
        m_anHeight[i] = bm.bmHeight;
        // BUG(LD-100): the image is deleted while selected; OnDestroy's RestoreDC deselects it,
        // but the CBitmap no longer holds the handle then.
        m_aDCs[i].Attach(CreateCompatibleDC(NULL));
        m_aDCs[i].SaveDC();
        m_aDCs[i].SelectObject(&m_aBitmaps[i]);
        m_aBitmaps[i].DeleteObject();
    }

    CRect rc(x, y, x + m_anWidth[PART_BACK], y + m_anHeight[PART_BACK]);
    LPCTSTR pszClass = AfxRegisterWndClass(0, LoadCursorA(NULL, IDC_ARROW),
                                           (HBRUSH)GetStockObject(NULL_BRUSH), NULL);
    Create(pszClass, "", WS_CHILD | WS_VISIBLE, rc, pParent, nID, NULL);

    CBitmap bitmap;
    CDC* pDC = CDC::FromHandle(::GetDC(m_hWnd));
    bitmap.Attach(CreateCompatibleBitmap(pDC->m_hDC, m_anWidth[PART_BACK],
                                         m_anHeight[PART_BACK]));
    m_dcBack.Attach(CreateCompatibleDC(pDC->m_hDC));
    m_dcBack.SaveDC();
    // BUG(LD-100): the back buffer is deleted while selected.
    m_dcBack.SelectObject(&bitmap);
    bitmap.DeleteObject();
    ::ReleaseDC(m_hWnd, pDC->m_hDC);

    m_byUpState = 0;
    m_byThumbState = 0;
    m_byDownState = 0;
    m_nLineStep = 1;
    m_nPageStep = 10;
    UpdateRects();
    m_nRange = 0;
    m_nPos = 0;
    return TRUE;
}

BOOL CImgScrollBar::SetRange(int nRange, int nLineStep, int nPageStep)
{
    m_nRange = nRange;
    m_nPos = 0;
    m_nLineStep = nLineStep;
    m_nPageStep = nPageStep;
    return UpdateRects();
}

int CImgScrollBar::GetPos() const
{
    return m_nPos;
}

void CImgScrollBar::Scroll(int nDelta)
{
    if (IsWindowVisible())
        ScrollBy(nDelta);
}

BOOL CImgScrollBar::PreTranslateMessage(MSG* pMsg)
{
    if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_ESCAPE)
        return TRUE;
    return CWnd::PreTranslateMessage(pMsg);
}

BOOL CImgScrollBar::UpdateRects()
{
    SetRect(&m_rcUp, 0, 0, m_anWidth[PART_UP], m_anHeight[PART_UP]);
    SetRect(&m_rcDown, 0, m_anHeight[PART_BACK] - m_anHeight[PART_DOWN] - 2,
            m_anWidth[PART_DOWN], m_anHeight[PART_BACK]);
    m_nThumbMin = m_anHeight[PART_UP] + 1;
    m_nThumbMax = m_anHeight[PART_BACK] - m_anHeight[PART_DOWN] - m_anHeight[PART_THUMB] - 1;
    return SetRect(&m_rcThumb, 0, m_anHeight[PART_UP], m_anWidth[PART_THUMB],
                   m_anHeight[PART_UP] + m_anHeight[PART_THUMB]);
}

// BUG(LD-123): a disabled bar draws the arrows' state 3, which lies right of the three-state
// images.
BOOL CImgScrollBar::Draw(CDC* pDC)
{
    int nUp;
    int nDown;
    if (GetStyle() & WS_DISABLED)
    {
        nUp = 3;
        nDown = 3;
    }
    else
    {
        nUp = m_byUpState;
        nDown = m_byDownState;
    }

    BitBlt(m_dcBack.m_hDC, 0, 0, m_anWidth[PART_BACK], m_anHeight[PART_BACK],
           m_aDCs[PART_BACK].GetSafeHdc(), 0, 0, SRCCOPY);
    BitBlt(m_dcBack.m_hDC, 1, 0, m_anWidth[PART_UP], m_anHeight[PART_UP],
           m_aDCs[PART_UP].GetSafeHdc(), nUp * m_anWidth[PART_UP], 0, SRCCOPY);
    BitBlt(m_dcBack.m_hDC, 1, m_rcDown.top, m_anWidth[PART_DOWN], m_anHeight[PART_DOWN],
           m_aDCs[PART_DOWN].GetSafeHdc(), nDown * m_anWidth[PART_DOWN], 0, SRCCOPY);
    BitBlt(m_dcBack.m_hDC, 1, m_rcThumb.top, m_anWidth[PART_THUMB], m_anHeight[PART_THUMB],
           m_aDCs[PART_THUMB].GetSafeHdc(), 0, 0, SRCCOPY);
    return BitBlt(pDC->m_hDC, 0, 0, m_anWidth[PART_BACK], m_anHeight[PART_BACK],
                  m_dcBack.GetSafeHdc(), 0, 0, SRCCOPY);
}

void CImgScrollBar::ScrollBy(int nDelta)
{
    int nRange = m_nRange;
    int nTop;
    if (nRange == 0)
    {
        nTop = m_nThumbMax;
    }
    else
    {
        m_nPos += nDelta;
        if (m_nPos < 0)
            m_nPos = 0;
        else if (m_nPos > nRange)
            m_nPos = nRange;

        if (m_nPos == 0)
        {
            nTop = m_nThumbMin;
        }
        else
        {
            float fRatio = (float)nRange / (float)m_nPos;
            if (fRatio == 0.0f)
                return;
            nTop = m_nThumbMin + (int)((m_nThumbMax - m_nThumbMin) / fRatio);
        }
    }
    SetRect(&m_rcThumb, 0, nTop, m_anWidth[PART_THUMB], nTop + m_anHeight[PART_THUMB]);
    NotifyParent();
}

// BUG(LD-124): the degenerate branches store thumb pixel positions as the scroll position.
void CImgScrollBar::SyncPosToThumb()
{
    if (m_rcThumb.top == 0)
    {
        m_nPos = m_nThumbMin;
        return;
    }
    float fRatio = (float)(m_nThumbMax - m_nThumbMin) / (float)(m_rcThumb.top - m_nThumbMin);
    if (fRatio == 0.0f)
    {
        m_nPos = m_nThumbMax;
        return;
    }
    m_nPos = (int)(m_nRange / fRatio);
    NotifyParent();
}

void CImgScrollBar::NotifyParent()
{
    LONG nID = GetWindowLongA(m_hWnd, GWL_ID);
    CWnd* pParent = CWnd::FromHandle(::GetParent(m_hWnd));
    ::PostMessageA(pParent->m_hWnd, WM_COMMAND, nID, 0);
    ::InvalidateRect(m_hWnd, NULL, TRUE);
}

void CImgScrollBar::Redraw()
{
    CDC* pDC = CDC::FromHandle(::GetDC(m_hWnd));
    Draw(pDC);
    ::ReleaseDC(m_hWnd, pDC->m_hDC);
}

void CImgScrollBar::OnPaint()
{
    CPaintDC dc(this);
    Draw(&dc);
}

void CImgScrollBar::OnDestroy()
{
    CWnd::OnDestroy();
    for (int i = 0; i < PART_COUNT; ++i)
    {
        if (m_aDCs[i].m_hDC)
        {
            m_aDCs[i].RestoreDC(-1);
            m_aDCs[i].DeleteDC();
            m_aBitmaps[i].DeleteObject();
        }
    }
}

void CImgScrollBar::OnLButtonDown(UINT nFlags, CPoint point)
{
    CWnd* pCapture = CWnd::FromHandle(::GetCapture());
    if (pCapture && pCapture->m_hWnd == m_hWnd)
        return;

    ::KillTimer(m_hWnd, TIMER_HOVER);
    CWnd::FromHandle(::SetCapture(m_hWnd));

    if (PtInRect(&m_rcUp, point) == TRUE)
    {
        m_byUpState = 2;
        ScrollBy(-m_nLineStep);
        ::SetTimer(m_hWnd, TIMER_LINE_UP, REPEAT_TIME, NULL);
        m_byDownState = 1;
        m_byThumbState = 1;
    }
    else
    {
        m_byUpState = 1;
        if (PtInRect(&m_rcDown, point) == TRUE)
        {
            m_byDownState = 2;
            ScrollBy(m_nLineStep);
            ::SetTimer(m_hWnd, TIMER_LINE_DOWN, REPEAT_TIME, NULL);
            m_byThumbState = 1;
        }
        else
        {
            m_byDownState = 1;
            if (PtInRect(&m_rcThumb, point) == TRUE)
            {
                m_byThumbState = 2;
                m_ptDrag = point;
            }
            else
            {
                // A click on the track pages towards it until the thumb reaches the point.
                m_byThumbState = 1;
                if (m_rcUp.bottom < point.y && m_rcThumb.top > point.y)
                {
                    ScrollBy(-m_nPageStep);
                    m_ptPage = point;
                    ::SetTimer(m_hWnd, TIMER_PAGE_UP, REPEAT_TIME, NULL);
                }
                else if (m_rcDown.top > point.y && m_rcThumb.bottom < point.y)
                {
                    ScrollBy(m_nPageStep);
                    m_ptPage = point;
                    ::SetTimer(m_hWnd, TIMER_PAGE_DOWN, REPEAT_TIME, NULL);
                }
            }
        }
    }

    Redraw();
    CWnd::OnLButtonDown(nFlags, point);
}

void CImgScrollBar::OnLButtonUp(UINT nFlags, CPoint point)
{
    CWnd* pCapture = CWnd::FromHandle(::GetCapture());
    if (pCapture && pCapture->m_hWnd == m_hWnd)
    {
        ReleaseCapture();
        ::SetTimer(m_hWnd, TIMER_HOVER, HOVER_TIME, NULL);
        CRect rc;
        ::GetClientRect(m_hWnd, &rc);

        // Gives the focus back to the window that had it, or to the parent.
        CWnd* pFocus = CWnd::FromHandle(::GetFocus());
        if (pFocus && pFocus->m_hWnd == m_hWnd)
        {
            CWnd* pWnd = m_pOldFocus;
            if (!pWnd || !::IsWindow(pWnd->m_hWnd) || pWnd->m_hWnd == m_hWnd)
                pWnd = CWnd::FromHandle(::GetParent(m_hWnd));
            pWnd->SetFocus();
        }

        ::KillTimer(m_hWnd, TIMER_LINE_UP);
        ::KillTimer(m_hWnd, TIMER_LINE_DOWN);
        ::KillTimer(m_hWnd, TIMER_PAGE_UP);
        ::KillTimer(m_hWnd, TIMER_PAGE_DOWN);
        m_byUpState = 0;
        m_byThumbState = 0;
        m_byDownState = 0;
        if (m_nRange == 0)
        {
            SetRect(&m_rcThumb, 0, m_nThumbMax, m_anWidth[PART_THUMB],
                    m_nThumbMax + m_anHeight[PART_THUMB]);
        }
        Redraw();
    }
    CWnd::OnLButtonUp(nFlags, point);
}

void CImgScrollBar::OnMouseMove(UINT nFlags, CPoint point)
{
    Redraw();
    CWnd* pCapture = CWnd::FromHandle(::GetCapture());
    if (!pCapture || pCapture->m_hWnd != m_hWnd)
        ::SetTimer(m_hWnd, TIMER_HOVER, HOVER_TIME, NULL);

    if (m_byThumbState == 2)
    {
        int nTop = point.y - m_ptDrag.y + m_rcThumb.top;
        SetRect(&m_rcThumb, 0, nTop, m_anWidth[PART_THUMB], nTop + m_anHeight[PART_THUMB]);
        BOOL bFree = TRUE;
        if (m_rcThumb.top < m_nThumbMin)
        {
            SetRect(&m_rcThumb, 0, m_nThumbMin, m_anWidth[PART_THUMB],
                    m_nThumbMin + m_anHeight[PART_THUMB]);
            bFree = FALSE;
        }
        if (m_rcThumb.top <= m_nThumbMax)
        {
            // The drag point only follows the mouse while the thumb is not clamped.
            if (bFree == TRUE)
                m_ptDrag = point;
        }
        else
        {
            SetRect(&m_rcThumb, 0, m_nThumbMax, m_anWidth[PART_THUMB],
                    m_nThumbMax + m_anHeight[PART_THUMB]);
        }
        SyncPosToThumb();
    }
    else
    {
        m_byUpState = (BYTE)PtInRect(&m_rcUp, point);
        m_byDownState = (BYTE)PtInRect(&m_rcDown, point);
        m_byThumbState = (BYTE)PtInRect(&m_rcThumb, point);
    }
    CWnd::OnMouseMove(nFlags, point);
}

void CImgScrollBar::OnSetFocus(CWnd* pOldWnd)
{
    CWnd::OnSetFocus(pOldWnd);
    m_pOldFocus = pOldWnd;
}

void CImgScrollBar::OnTimer(UINT_PTR nIDEvent)
{
    switch (nIDEvent)
    {
    case TIMER_LINE_UP:
        ScrollBy(-m_nLineStep);
        break;
    case TIMER_LINE_DOWN:
        ScrollBy(m_nLineStep);
        break;
    case TIMER_PAGE_UP:
        ScrollBy(-m_nPageStep);
        if (m_rcThumb.top <= m_ptPage.y)
            ::KillTimer(m_hWnd, nIDEvent);
        break;
    case TIMER_PAGE_DOWN:
        ScrollBy(m_nPageStep);
        if (m_rcThumb.bottom >= m_ptPage.y)
            ::KillTimer(m_hWnd, nIDEvent);
        break;
    case TIMER_HOVER:
        {
            // Ends the hover states once the mouse has left the bar.
            CRect rc;
            ::GetClientRect(m_hWnd, &rc);
            ClientToScreen(&rc);
            POINT pt;
            GetCursorPos(&pt);
            if (PtInRect(&rc, pt))
                return;
            ::KillTimer(m_hWnd, TIMER_HOVER);
            m_byUpState = 0;
            m_byThumbState = 0;
            m_byDownState = 0;
            Redraw();
        }
        return;
    }
    ::InvalidateRect(m_hWnd, NULL, FALSE);
    CWnd::OnTimer(nIDEvent);
}
