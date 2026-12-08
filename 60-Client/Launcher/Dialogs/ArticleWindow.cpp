#include "Launcher/StdAfx.h"

#include "ArticleWindow.h"

#include <mbstring.h>
#include <shellapi.h>

#include "Launcher/BSClientDlg.h"
#include "Launcher/Net/ClientNetData.h"
#include "Launcher/ImageResource.h"
#include "Launcher/LauncherConfig.h"

namespace
{
    // Elements of launcher\refresources.txt.
    enum
    {
        REF_ARTICLE_WINDOW      = 3,
        REF_ARTICLE_SCROLLBAR   = 4,
        REF_ARTICLE_IMAGE       = 6,        // the panel's part of the background image
        REF_ARTICLE_1006        = 1006,     // read, not used
        REF_ARTICLE_FRAME       = 3004,     // size of window_update.dat
    };

    enum
    {
        TIMER_LINK_HOVER        = 100,
        LINK_HOVER_INTERVAL     = 100,
        TEXT_TOP                = 30,       // the text starts 30 pixels below the client top
        LINES_PER_PAGE          = 10,
    };
}

CArticleWindow::CArticleWindow(CWnd* pParent)
    : CDialog(CArticleWindow::IDD, pParent)
{
    m_hLinkCursor = NULL;
    m_hOldCursor = NULL;
    m_bOverLink = false;
    m_bLinkUnderline = true;
    m_crLink = RGB(0, 0, 255);
    m_back.pOldBitmap = NULL;
    m_bg.pOldBitmap = NULL;
}

void CArticleWindow::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CArticleWindow, CDialog)
    ON_WM_ERASEBKGND()
    ON_WM_LBUTTONDOWN()
    ON_WM_DESTROY()
    ON_WM_TIMER()
    ON_WM_SETCURSOR()
    // ON_WM_MOUSEWHEEL with another handler name (OnMouseWheel is called by the main window).
    { WM_MOUSEWHEEL, 0, 0, 0, AfxSig_bwsp,
      (AFX_PMSG)(AFX_PMSGW)(static_cast<BOOL (AFX_MSG_CALL CWnd::*)(UINT, short, CPoint)>(
          &CArticleWindow::OnMouseWheelDefault)) },
END_MESSAGE_MAP()

BOOL CArticleWindow::OnInitDialog()
{
    CDialog::OnInitDialog();
    return TRUE;
}

LONG CArticleWindow::GetRegKey(HKEY hKey, LPCSTR pszSubKey, LPSTR pszData)
{
    HKEY hSubKey;
    LONG lResult = RegOpenKeyExA(hKey, pszSubKey, 0, KEY_QUERY_VALUE, &hSubKey);
    if (lResult == ERROR_SUCCESS)
    {
        LONG cbData = MAX_PATH;
        char szData[MAX_PATH];
        RegQueryValueA(hSubKey, NULL, szData, &cbData);
        lstrcpyA(pszData, szData);
        RegCloseKey(hSubKey);
    }
    return lResult;
}

HINSTANCE CArticleWindow::OpenUrl(LPCSTR pszUrl, int nShowCmd)
{
    char szKey[2 * MAX_PATH];
    HINSTANCE hResult = ShellExecuteA(NULL, "open", pszUrl, NULL, NULL, nShowCmd);
    if ((UINT_PTR)hResult > HINSTANCE_ERROR)
        return hResult;

    // The command of the .htm handler, its "%1" replaced by the URL.
    if (GetRegKey(HKEY_CLASSES_ROOT, ".htm", szKey) != ERROR_SUCCESS)
        return hResult;
    lstrcatA(szKey, "\\shell\\open\\command");
    if (GetRegKey(HKEY_CLASSES_ROOT, szKey, szKey) != ERROR_SUCCESS)
        return hResult;
    char* pszArg = (char*)_mbsstr((unsigned char*)szKey, (const unsigned char*)"\"%1\"");
    if (!pszArg)
        pszArg = (char*)_mbsstr((unsigned char*)szKey, (const unsigned char*)"%1");
    if (pszArg)
        *pszArg = 0;
    else
        pszArg = szKey + lstrlenA(szKey) - 1;
    // BUG(LD-142): the URL is appended to the 520-byte buffer without a length check.
    lstrcatA(pszArg, " ");
    lstrcatA(pszArg, pszUrl);
    return (HINSTANCE)(UINT_PTR)WinExec(szKey, nShowCmd);
}

BOOL CArticleWindow::DrawBackground()
{
    REF_RECT ref = GetRefRect(REF_ARTICLE_IMAGE);
    PatBlt(m_back.dc.m_hDC, 0, 0, m_rcClient.right - m_rcClient.left,
           m_rcClient.bottom - m_rcClient.top, WHITENESS);
    return m_back.dc.BitBlt(0, 0, m_rcClient.right - m_rcClient.left,
                            m_rcClient.bottom - m_rcClient.top, &m_bg.dc, ref.nX, ref.nY, SRCCOPY);
}

BOOL CArticleWindow::OnEraseBkgnd(CDC* pDC)
{
    pDC->BitBlt(0, 0, m_rcClient.right - m_rcClient.left, m_rcClient.bottom - m_rcClient.top,
                &m_back.dc, 0, 0, SRCCOPY);
    return TRUE;
}

void CArticleWindow::Redraw()
{
    if (!IsWindow(m_hWnd) || !::IsWindowVisible(m_hWnd))
        return;
    DrawBackground();
    m_HTMLDrawer.Draw(&m_back.dc, m_ScrollBar.GetPos(), m_crLink, m_bLinkUnderline);
}

// BUG(LD-141): m_hLinkCursor is never set; leaving a link sets the cursor to NULL.
void CArticleWindow::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent != TIMER_LINK_HOVER)
        return;

    POINT pt;
    GetCursorPos(&pt);
    ::ScreenToClient(m_hWnd, &pt);
    RECT rcLine;
    if (!m_HTMLDrawer.GetLineRect(m_ScrollBar.GetPos(), &rcLine))
        return;
    pt.y = pt.y + rcLine.top - TEXT_TOP;

    // The dirty rectangle is not initialised and, once moved, not used.
    CRect rcDirty;
    CHTMLAtom* pAtom;
    if (m_HTMLDrawer.GetLinkAt(&pt, &pAtom))
    {
        if (m_HTMLDrawer.SetHover(pAtom, &rcDirty))
        {
            rcDirty.top -= rcLine.top;
            rcDirty.bottom -= rcLine.top;
            Redraw();
            ::InvalidateRect(m_hWnd, NULL, TRUE);
        }
        if (!m_bOverLink && m_hLinkCursor)
            m_hOldCursor = SetCursor(m_hLinkCursor);
        m_bOverLink = true;
    }
    else
    {
        if (m_HTMLDrawer.SetHover(NULL, &rcDirty))
        {
            rcDirty.top -= rcLine.top;
            rcDirty.bottom -= rcLine.top;
            Redraw();
            ::InvalidateRect(m_hWnd, NULL, TRUE);
        }
        if (m_bOverLink)
            SetCursor(m_hOldCursor);
        m_bOverLink = false;
    }
}

BOOL CArticleWindow::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
    if (m_bOverLink && m_hLinkCursor)
    {
        SetCursor(m_hLinkCursor);
        return TRUE;
    }
    return (BOOL)Default();
}

BOOL CArticleWindow::RedrawText()
{
    if (!IsWindow(m_hWnd) || !::IsWindowVisible(m_hWnd))
        return FALSE;
    Redraw();
    // Without the scroll bar's 20 pixels on the right.
    RECT rc;
    rc.left = m_rcClient.left;
    rc.top = m_rcClient.top;
    rc.right = m_rcClient.right - 20;
    rc.bottom = m_rcClient.bottom;
    return ::InvalidateRect(m_hWnd, &rc, TRUE);
}

void CArticleWindow::OnLButtonDown(UINT nFlags, CPoint point)
{
    POINT pt;
    GetCursorPos(&pt);
    ::ScreenToClient(m_hWnd, &pt);
    RECT rcLine;
    if (m_HTMLDrawer.GetLineRect(m_ScrollBar.GetPos(), &rcLine))
    {
        pt.y = pt.y + rcLine.top - TEXT_TOP;
        CHTMLAtom* pAtom;
        if (m_HTMLDrawer.GetLinkAt(&pt, &pAtom))
            OpenUrl(pAtom->m_strLink, SW_SHOW);
    }
    Default();
}

BOOL CArticleWindow::OnCommand(WPARAM wParam, LPARAM lParam)
{
    if (wParam == IDC_ARTICLE_SCROLLBAR)
        RedrawText();
    return CDialog::OnCommand(wParam, lParam);
}

BOOL CArticleWindow::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
    if (!IsWindow(m_hWnd) || !::IsWindowVisible(m_hWnd))
        return FALSE;
    // Less than a notch (or down) scrolls down.
    m_ScrollBar.Scroll(zDelta / WHEEL_DELTA <= 0 ? 1 : -1);
    RedrawText();
    return TRUE;
}

BOOL CArticleWindow::OnMouseWheelDefault(UINT nFlags, short zDelta, CPoint pt)
{
    return (BOOL)Default();
}

// BUG(LD-143): window_update.dat is copied with its position added to its size.
// BUG(LD-100): the back buffer and background bitmaps are deleted while selected.
void CArticleWindow::CreateBackBuffers()
{
    CDC* pDC = CDC::FromHandle(::GetDC(m_hWnd));
    CBitmap bmBack;
    m_back.dc.Attach(CreateCompatibleDC(pDC ? pDC->m_hDC : NULL));
    bmBack.Attach(CreateCompatibleBitmap(pDC->m_hDC, m_rcClient.right - m_rcClient.left,
                                         m_rcClient.bottom - m_rcClient.top));
    m_back.pOldBitmap = m_back.dc.SelectObject(&bmBack);
    m_back.dc.SetBkMode(TRANSPARENT);
    m_back.dc.SetTextColor(RGB(0, 0, 0));

    // The background image; its old bitmap is not kept.
    CBitmap bmBg;
    m_bg.dc.Attach(CreateCompatibleDC(pDC->m_hDC));
    if (g_byBackgroundType)
        GetImageBitmap("\\Launcher_Europe\\bg_5.dat", &bmBg);
    else
        GetImageBitmap("\\Launcher_Europe\\bg_4.dat", &bmBg);
    m_bg.dc.SelectObject(&bmBg);
    bmBg.DeleteObject();

    // The panel frame drawn into the background image.
    CDC dcFrame;
    dcFrame.Attach(CreateCompatibleDC(pDC->m_hDC));
    CBitmap bmFrame;
    GetImageBitmap("\\Launcher\\window_update.dat", &bmFrame);
    CBitmap* pOldFrame = dcFrame.SelectObject(&bmFrame);
    REF_RECT refFrame = GetRefRect(REF_ARTICLE_FRAME);
    REF_RECT refPos = GetRefRect(REF_ARTICLE_IMAGE);
    BitBlt(m_bg.dc.m_hDC, refPos.nX, refPos.nY, refPos.nX + refFrame.nWidth,
           refPos.nY + refFrame.nHeight, dcFrame.m_hDC, 0, 0, SRCCOPY);
    dcFrame.SelectObject(pOldFrame);
    bmFrame.DeleteObject();
    dcFrame.DeleteDC();

    // Clips the window DC that is released right after.
    CRgn rgn;
    rgn.Attach(CreateRectRgn(m_rcClient.left, m_rcClient.top, m_rcClient.right,
                             m_rcClient.bottom));
    pDC->SelectClipRgn(&rgn);
    ::ReleaseDC(m_hWnd, pDC->m_hDC);
}

void CArticleWindow::CreateScrollBar()
{
    GetRefRect(REF_ARTICLE_WINDOW);
    REF_RECT ref = GetRefRect(REF_ARTICLE_SCROLLBAR);
    m_ScrollBar.CreateBar(this, IDC_ARTICLE_SCROLLBAR, ref.nX, ref.nY,
                          "\\Launcher\\scroll_up.dat", "\\Launcher\\scroll_move.dat",
                          "\\Launcher\\scroll_down.dat", "\\Launcher\\scroll_back.dat");
    m_ScrollBar.ShowWindow(SW_HIDE);
}

void CArticleWindow::CreateControls()
{
    GetRefRect(REF_ARTICLE_1006);
    CreateScrollBar();
}

BOOL CArticleWindow::Init()
{
    ::GetClientRect(m_hWnd, &m_rcClient);
    CreateBackBuffers();
    CreateControls();
    return DrawBackground();
}

// Only the back buffer's old bitmap is selected back (the background's was not kept); the
// default WM_DESTROY handling is skipped. (The original calls the protected static
// CDC::SelectGdiObject, ::SelectObject plus CGdiObject::FromHandle; the handle object is not used.)
void CArticleWindow::OnDestroy()
{
    if (m_bg.pOldBitmap)
        ::SelectObject(m_bg.dc.m_hDC, m_bg.pOldBitmap->m_hObject);
    m_bg.dc.DeleteDC();
    if (m_back.pOldBitmap)
        ::SelectObject(m_back.dc.m_hDC, m_back.pOldBitmap->m_hObject);
    m_back.dc.DeleteDC();
}

BOOL CArticleWindow::ShowNotice(const CLIENT_NOTICE* pNotice)
{
    CDC* pDC = CDC::FromHandle(::GetDC(m_hWnd));
    m_Font.m_dSize = 9.0;
    RECT rcText;
    rcText.left = m_rcClient.left + 10;
    rcText.top = m_rcClient.top + TEXT_TOP;
    rcText.right = m_rcClient.right - 20;
    rcText.bottom = m_rcClient.bottom - 5;
    m_Font.m_crColor = RGB(255, 255, 255);
    {
        CString strText(pNotice->strArticle.c_str());
        m_HTMLDrawer.SetText(pDC, strText, &m_Font, &rcText, 0);
    }

    m_ScrollBar.SetRange((int)m_HTMLDrawer.m_arrLines.GetSize(), 1, LINES_PER_PAGE);
    if (m_HTMLDrawer.m_arrLines.GetSize() <= LINES_PER_PAGE)
    {
        m_ScrollBar.ShowWindow(SW_HIDE);
    }
    else
    {
        m_ScrollBar.ShowWindow(SW_SHOW);
        ::InvalidateRect(m_ScrollBar.m_hWnd, NULL, TRUE);
    }
    Redraw();
    ::ReleaseDC(m_hWnd, pDC->m_hDC);
    ::SetTimer(m_hWnd, TIMER_LINK_HOVER, LINK_HOVER_INTERVAL, NULL);
    return ::InvalidateRect(m_hWnd, NULL, TRUE);
}
