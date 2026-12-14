#include "Launcher/StdAfx.h"

#include "Launcher/ImgComboBox.h"

#include "Launcher/ImageResource.h"
#include "Launcher/MemDC.h"

CImgComboBox::CImgComboBox()
{
    m_bSingleImage = FALSE;
    m_bTracking = FALSE;
    m_byState = STATE_NORMAL;
    m_pState = &m_aStates[0];
    m_pItemFont = NULL;
    m_nTextOffsetX = 0;
    m_nTextOffsetY = 0;
    m_crBack = RGB(0, 0, 0);
    m_crText = RGB(255, 255, 255);
}

CImgComboBox::~CImgComboBox()
{
    DeleteMemDC(m_dcBox);
    DeleteMemDC(m_aStates[0].dc);
    m_brBack.DeleteObject();
}

BEGIN_MESSAGE_MAP(CImgComboBox, CComboBox)
    ON_WM_PAINT()
    ON_MESSAGE(WM_MOUSEHOVER, &CImgComboBox::OnMouseHover)
    ON_MESSAGE(WM_MOUSELEAVE, &CImgComboBox::OnMouseLeave)
    ON_WM_MOUSEMOVE()
    ON_CONTROL_REFLECT(CBN_KILLFOCUS, &CImgComboBox::OnCbnKillfocus)
    ON_CONTROL_REFLECT(CBN_DROPDOWN, &CImgComboBox::OnCbnDropdown)
    ON_CONTROL_REFLECT(CBN_CLOSEUP, &CImgComboBox::OnCbnCloseup)
    ON_CONTROL_REFLECT(CBN_SELCHANGE, &CImgComboBox::OnCbnSelchange)
    ON_WM_CTLCOLOR()
END_MESSAGE_MAP()

BOOL CImgComboBox::Create(DWORD dwStyle, const RECT& rect, CWnd* pParentWnd, UINT nID)
{
    m_nID = nID;
    return CComboBox::Create(dwStyle, rect, pParentWnd, nID);
}

// When an image is missing the box stays in the three-image mode, whose images are never loaded.
BOOL CImgComboBox::LoadImages(const char* pszBox, const char* pszButton)
{
    COMBOBOXINFO cbi;
    cbi.cbSize = sizeof(cbi);
    if (!::GetComboBoxInfo(m_hWnd, &cbi))
        return FALSE;
    CopyRect(&m_rcButton, &cbi.rcButton);
    CopyRect(&m_rcItem, &cbi.rcItem);

    // The item area is the client area left of the button.
    CRect rc(m_rcButton);
    ::GetClientRect(m_hWnd, &rc);
    m_rcButton.right = rc.right;
    ::GetClientRect(m_hWnd, &m_rcItem);
    m_rcItem.right = m_rcButton.left;
    m_rcButton.top = m_rcItem.top;
    m_rcButton.bottom = m_rcItem.bottom;

    CBitmap bitmap;
    BITMAP bm;
    CDC* pDC = CDC::FromHandle(::GetDC(m_hWnd));
    if (!GetImageBitmap(pszBox, &bitmap))
    {
        ::ReleaseDC(m_hWnd, pDC->m_hDC);
        return FALSE;
    }
    // Both images stay selected; the destructor deletes them with the DCs.
    m_dcBox.Attach(CreateCompatibleDC(pDC ? pDC->m_hDC : NULL));
    m_dcBox.SelectObject(&bitmap);
    GetObjectA(bitmap.m_hObject, sizeof(BITMAP), &bm);
    bitmap.Detach();
    m_nBoxWidth = bm.bmWidth;
    m_nBoxHeight = bm.bmHeight;

    if (!GetImageBitmap(pszButton, &bitmap))
    {
        ::ReleaseDC(m_hWnd, pDC->m_hDC);
        return FALSE;
    }
    m_aStates[0].dc.CreateCompatibleDC(pDC);
    m_aStates[0].dc.SelectObject(&bitmap);
    GetObjectA(bitmap.m_hObject, sizeof(BITMAP), &bm);
    bitmap.Detach();
    m_aStates[0].cx = bm.bmWidth;
    m_aStates[0].cy = bm.bmHeight;
    ::ReleaseDC(m_hWnd, pDC->m_hDC);

    m_bSingleImage = TRUE;
    m_brBack.Attach(CreateSolidBrush(m_crBack));
    return TRUE;
}

void CImgComboBox::SetItemFont(CFont* pFont)
{
    ::SendMessageA(m_hWnd, WM_SETFONT, (WPARAM)(pFont ? pFont->m_hObject : NULL), TRUE);
    m_pItemFont = pFont;
}

void CImgComboBox::OffsetItemRect(int dx, int dy)
{
    m_rcItem.bottom += dy;
    m_rcItem.right += dx;
    m_rcButton.top = m_rcItem.top;
    m_rcButton.bottom = m_rcItem.bottom;
}

void CImgComboBox::OffsetListRect(int dx, int dy)
{
    m_nTextOffsetX += dx;
    m_nTextOffsetY += dy;
}

void CImgComboBox::OnPaint()
{
    CPaintDC dc(this);

    if (!m_bSingleImage)
    {
        if (m_byState == STATE_HOVER)
            m_pState = &m_aStates[1];
        else if (m_byState == STATE_DROPPED)
            m_pState = &m_aStates[2];
        else
            m_pState = &m_aStates[0];
        StretchBlt(dc.m_hDC, m_rcButton.left, m_rcButton.top, m_rcButton.right - m_rcButton.left,
                   m_rcButton.bottom - m_rcButton.top, m_pState->dc.GetSafeHdc(), 0, 0,
                   m_pState->cx, m_pState->cy, SRCCOPY);
    }
    else
    {
        // Top to bottom: normal, dropped, hover.
        m_pState = &m_aStates[0];
        int ySrc = 0;
        if (m_byState == STATE_HOVER)
            ySrc = 2 * (m_aStates[0].cy / 3);
        else if (m_byState == STATE_DROPPED)
            ySrc = m_aStates[0].cy / 3;
        StretchBlt(dc.m_hDC, m_rcButton.left, m_rcButton.top, m_rcButton.right - m_rcButton.left,
                   m_rcButton.bottom - m_rcButton.top, m_aStates[0].dc.GetSafeHdc(), 0, ySrc,
                   m_aStates[0].cx, m_aStates[0].cy / 3, SRCCOPY);
    }

    StretchBlt(dc.m_hDC, m_rcItem.left, m_rcItem.top, m_rcItem.right - m_rcItem.left,
               m_rcItem.bottom - m_rcItem.top, m_dcBox.GetSafeHdc(), 0, 0, m_nBoxWidth,
               m_nBoxHeight, SRCCOPY);

    int nSel = (int)::SendMessageA(m_hWnd, CB_GETCURSEL, 0, 0);
    if (nSel >= 0)
    {
        if (m_pItemFont)
            dc.SelectObject(m_pItemFont);
        CString strText;
        CRect rcText(m_rcItem.left + m_nTextOffsetX, m_rcItem.top + m_nTextOffsetY,
                     m_rcItem.right, m_rcItem.bottom);
        GetLBText(nSel, strText);
        dc.SetBkMode(TRANSPARENT);
        dc.SetTextColor(m_crText);
        dc.DrawText(strText, strText.GetLength(), &rcText, DT_CENTER);
    }
}

LRESULT CImgComboBox::OnMouseHover(WPARAM, LPARAM)
{
    m_bTracking = TRUE;
    m_byState = STATE_HOVER;
    ::InvalidateRect(m_hWnd, NULL, FALSE);
    return 1;
}

LRESULT CImgComboBox::OnMouseLeave(WPARAM, LPARAM)
{
    m_bTracking = FALSE;
    m_byState = STATE_NORMAL;
    ::InvalidateRect(m_hWnd, NULL, FALSE);
    return 1;
}

void CImgComboBox::OnMouseMove(UINT nFlags, CPoint point)
{
    TrackMouseHover(m_hWnd, m_bTracking);
    CComboBox::OnMouseMove(nFlags, point);
}

void CImgComboBox::OnCbnKillfocus()
{
    ::RedrawWindow(m_hWnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
}

void CImgComboBox::OnCbnDropdown()
{
    m_byState = STATE_DROPPED;
    ::InvalidateRect(m_hWnd, NULL, FALSE);
    ::RedrawWindow(m_hWnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
}

void CImgComboBox::OnCbnCloseup()
{
    ::InvalidateRect(m_hWnd, NULL, FALSE);
}

void CImgComboBox::OnCbnSelchange()
{
    ::InvalidateRect(m_hWnd, NULL, FALSE);
}

HBRUSH CImgComboBox::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    CComboBox::OnCtlColor(pDC, pWnd, nCtlColor);
    HBRUSH hBrush = (HBRUSH)m_brBack.GetSafeHandle();
    pDC->SetBkColor(m_crBack);
    pDC->SetTextColor(m_crText);
    return hBrush;
}
