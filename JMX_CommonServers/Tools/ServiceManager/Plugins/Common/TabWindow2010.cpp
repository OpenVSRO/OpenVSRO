#include "TabWindow2010.h"

#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Framework/WindowClass.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"

using namespace ServerFramework;

// 0x1000E730
CTabWindow::CTabWindow()
    : m_strFontFace("Arial", 5)
{
    m_pSelected = NULL;
    m_clrSelected = RGB(255, 255, 0);
    m_clrNormal = GetSysColor(COLOR_BTNFACE);
    m_nRows = 1;
    m_nFontSize = 8;
}

// 0x1000E810
CTabWindow::~CTabWindow()
{
}

// 0x1000E8B0 (the console's code)
bool CTabWindow::Create(HWND hParent, HINSTANCE hInstance)
{
    HCURSOR hCursor = LoadCursorA(NULL, IDC_ARROW);
    // Background brush 5 (system colour 4, COLOR_MENU).
    if (!SMC_RegisterWindowClass(hInstance, hCursor, "SMCTabWindow", (HBRUSH)(COLOR_MENU + 1)))
        return false;
    RECT rc = { 0, 0, 10, 10 };
    if (!CreateWin32Window(0, "SMCTabWindow", "SMCTabWindow", WS_CHILD | WS_VISIBLE, hParent,
                           hInstance, rc, NULL))
        return false;
    InsertMsgHandler(WM_PAINT, &CTabWindow::OnPaint);
    InsertMsgHandler(WM_SIZE, &CTabWindow::OnSize);
    InsertMsgHandler(WM_LBUTTONDOWN, &CTabWindow::OnLButtonDown);
    InsertMsgHandler(WM_ERASEBKGND, &CTabWindow::OnEraseBkgnd);
    HDC hDC = GetDC(m_hWnd);
    m_hMemDC = CreateCompatibleDC(hDC);
    m_hMemBitmap = CreateCompatibleBitmap(hDC, GetSystemMetrics(SM_CXFULLSCREEN),
                                          SMC_TAB_STRIP_HEIGHT);
    SelectObject(m_hMemDC, m_hMemBitmap);
    ReleaseDC(m_hWnd, hDC);
    return true;
}

// 0x1000EFF0
bool CTabWindow::AddTab(const char* pszName, HWND hWnd)
{
    SM_TAB_ITEM* pTab = new SM_TAB_ITEM;
    pTab->strName.assign(pszName, strlen(pszName));
    pTab->clrText = RGB(0, 0, 0);
    pTab->hWnd = hWnd;
    m_listTab.push_back(pTab);
    SetParent(hWnd, m_hWnd);
    m_pSelected = NULL;
    LayoutTabs();
    Redraw(RDW_INVALIDATE);
    return true;
}

// 0x1000E9B0
void CTabWindow::MeasureTabs()
{
    int nRows = 1;
    RECT rc;
    GetClientRect(&rc);
    CScopedFaceFont font(m_hMemDC, m_nFontSize, m_strFontFace.c_str());
    int x = 1;
    int nBottom = SMC_TAB_STRIP_HEIGHT;
    for (SMTabItemList::iterator it = m_listTab.begin(); it != m_listTab.end(); ++it)
    {
        SM_TAB_ITEM* pTab = *it;
        SIZE size;
        GetTextExtentPoint32A(m_hMemDC, pTab->strName.c_str(), (int)pTab->strName.size(),
                              &size);
        // A header that does not fit starts a new row (unless it is wider than the window).
        if (x + size.cx + 12 >= rc.right && size.cx < rc.right)
        {
            x = 1;
            ++nRows;
            nBottom += SMC_TAB_STRIP_HEIGHT;
        }
        pTab->rc.left = x;
        pTab->rc.top = nBottom - 14;
        pTab->rc.right = x + size.cx + 12;
        pTab->rc.bottom = nBottom;
        x = pTab->rc.right;
    }
    m_nRows = nRows;
}

// 0x1000F210
void CTabWindow::LayoutTabs()
{
    // Measured with the memory DC that is replaced next.
    MeasureTabs();
    HDC hDC = GetDC(m_hWnd);
    // The previous memory DC and bitmap are deleted first (the binary loses them, a GDI leak
    // per layout).
    if (m_hMemDC)
        DeleteDC(m_hMemDC);
    if (m_hMemBitmap)
        DeleteObject(m_hMemBitmap);
    m_hMemDC = CreateCompatibleDC(hDC);
    m_hMemBitmap = CreateCompatibleBitmap(hDC, GetSystemMetrics(SM_CXFULLSCREEN),
                                          m_nRows * SMC_TAB_STRIP_HEIGHT);
    SelectObject(m_hMemDC, m_hMemBitmap);
    ReleaseDC(m_hWnd, hDC);

    RECT rc;
    GetClientRect(&rc);
    for (SMTabItemList::iterator it = m_listTab.begin(); it != m_listTab.end(); ++it)
    {
        SM_TAB_ITEM* pTab = *it;
        int nStrip = m_nRows * SMC_TAB_STRIP_HEIGHT;
        MoveWindow(pTab->hWnd, 0, nStrip - 1, rc.right - rc.left, rc.bottom - nStrip + 1,
                   FALSE);
        ShowWindow(pTab->hWnd, pTab != m_pSelected ? SW_HIDE : SW_SHOW);
    }
    if (m_pSelected)
        SetFocus(m_pSelected->hWnd);
}

// 0x1000F130 (the console's code)
SM_TAB_ITEM* CTabWindow::HitTest(POINT pt)
{
    for (SMTabItemList::iterator it = m_listTab.begin(); it != m_listTab.end(); ++it)
    {
        if (PtInRect(&(*it)->rc, pt))
            return *it;
    }
    return NULL;
}

// 0x1000EB10
void CTabWindow::DrawTab(SM_TAB_ITEM* pTab, RECT /*rcClient*/)
{
    int x = pTab->rc.left;
    SIZE size;
    GetTextExtentPoint32A(m_hMemDC, pTab->strName.c_str(), (int)pTab->strName.size(), &size);
    int nTop = pTab->rc.top;
    if (m_pSelected == pTab)
        nTop -= 4;
    int nBottom = pTab->rc.bottom;
    int nRight = pTab->rc.right;
    POINT apt[4];
    apt[0].x = x;
    apt[0].y = nTop;
    apt[1].x = x;
    apt[1].y = nBottom - 1;
    apt[2].x = nRight + 6;
    apt[2].y = nBottom - 1;
    apt[3].x = nRight - 6;
    apt[3].y = nTop;
    {
        CGdiScopedPen pen(m_hMemDC, PS_SOLID, 1, RGB(0, 0, 0));
        CGdiScopedBrush brush(m_hMemDC, pTab == m_pSelected ? m_clrSelected : m_clrNormal);
        Polygon(m_hMemDC, apt, 4);
    }
    RECT rcText;
    rcText.left = x + 2;
    rcText.top = nTop;
    rcText.right = size.cx + x + 2;
    rcText.bottom = nBottom;
    SetTextColor(m_hMemDC, pTab->clrText);
    SetBkMode(m_hMemDC, TRANSPARENT);
    Gdi_DrawText(m_hMemDC, pTab->strName.c_str(), &rcText, DT_SINGLELINE | DT_VCENTER);
}

// 0x1000EC90
LRESULT CTabWindow::OnPaint(WPARAM, LPARAM)
{
    PAINTSTRUCT ps;
    BeginPaint(m_hWnd, &ps);
    HDC hDC = ps.hdc;
    RECT rc;
    GetClientRect(&rc);
    rc.bottom = SMC_TAB_STRIP_HEIGHT;
    Gdi_DrawRectFillOutline(m_hMemDC, &ps.rcPaint, GetSysColor(COLOR_BTNFACE),
                            GetSysColor(COLOR_BTNFACE));
    CScopedFaceFont font(m_hMemDC, m_nFontSize, m_strFontFace.c_str());
    for (SMTabItemList::iterator it = m_listTab.begin(); it != m_listTab.end(); ++it)
    {
        if (*it != m_pSelected)
            DrawTab(*it, rc);
    }
    if (m_pSelected)
        DrawTab(m_pSelected, rc);
    BitBlt(hDC, 0, 0, rc.right - rc.left, m_nRows * SMC_TAB_STRIP_HEIGHT, m_hMemDC, 0, 0,
           SRCCOPY);
    EndPaint(m_hWnd, &ps);
    return 0;
}

// 0x1000F1C0
LRESULT CTabWindow::OnSize(WPARAM, LPARAM)
{
    LayoutTabs();
    return 0;
}

// 0x1000F1D0
LRESULT CTabWindow::OnLButtonDown(WPARAM, LPARAM lParam)
{
    POINT pt;
    pt.x = (short)LOWORD(lParam);
    pt.y = (short)HIWORD(lParam);
    SM_TAB_ITEM* pTab = HitTest(pt);
    if (pTab)
    {
        m_pSelected = pTab;
        LayoutTabs();
        Redraw(RDW_INVALIDATE);
    }
    return 0;
}

// 0x1000F190: no background erase once a page is selected (it covers the client area).
LRESULT CTabWindow::OnEraseBkgnd(WPARAM wParam, LPARAM lParam)
{
    if (m_pSelected)
        return 1;
    return DefWindowProcA(m_hWnd, WM_ERASEBKGND, wParam, lParam);
}

// 0x1000EE70 (the console's code)
void CTabWindow::DeleteTabs()
{
    for (SMTabItemList::iterator it = m_listTab.begin(); it != m_listTab.end(); ++it)
        delete *it;
    m_listTab.clear();
}
