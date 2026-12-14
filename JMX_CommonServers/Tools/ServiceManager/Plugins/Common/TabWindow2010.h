#pragma once

#include <windows.h>
#include <string>

#include "ServerFramework/WindowBase.h"
#include "Tools/ServiceManager/Framework/TabItem.h"

// The tab window of the 2010 window framework (0xB4 bytes), compiled into the plugins built on
// it (SR_Scheduler.dll 688981b4 of 2010-12-02: vftable 0x1007E89C, 2 slots). It is the
// console's CTabWindow (...\ServiceManager\Framework\TabWindow.h, 0x90 bytes) grown by the font
// of the headers and by several rows of headers: the tabs that do not fit in the width wrap to
// a new row of SMC_TAB_STRIP_HEIGHT pixels, and the pages start below the last row. The headers
// are measured when the tabs are laid out (not when they are painted), with the window's own
// font (m_strFontFace, m_nFontSize; "Arial" 8). Create, HitTest and DeleteTabs are the console's
// code.
//
// The class has the same name as the console's (the RTTI of the plugin says CTabWindow); a
// plugin includes either this header or Framework\TabWindow.h, never both. The VAs are the ones
// of SR_Scheduler.dll.
class CTabWindow : public ServerFramework::CWindowBase
{
public:
    // 0x1000E730
    CTabWindow();
    // 0x1000E810 (deleting 0x1000E7F0): the tab items are not freed.
    virtual ~CTabWindow();

    // 0x1000E8B0: the window "SMCTabWindow" (child of hParent), its handlers and a memory DC of
    // the screen width and one row.
    bool Create(HWND hParent, HINSTANCE hInstance);
    // 0x1000EFF0: a tab for the window (which becomes a child of the tab window); no tab is
    // selected afterwards.
    bool AddTab(const char* pszName, HWND hWnd);
    // 0x1000F210: measures the headers, makes a new memory DC of m_nRows rows, moves every page
    // below the rows and shows only the selected one; the previous memory DC and bitmap are
    // deleted (the binary keeps them).
    void LayoutTabs();
    // 0x1000E9B0: the header rectangle of every tab (text width + 12, wrapping to a new row
    // when it does not fit in the client width) and the number of rows.
    void MeasureTabs();
    // 0x1000F130: the tab whose header contains the point, NULL if none.
    SM_TAB_ITEM* HitTest(POINT pt);
    // 0x1000EB10: the header of the tab into the memory DC (the selected one higher and in
    // m_clrSelected). rcClient is the client area with the bottom of one row.
    void DrawTab(SM_TAB_ITEM* pTab, RECT rcClient);
    // 0x1000EE70 (not referenced by SR_Scheduler): frees the tab items.
    void DeleteTabs();
    // 0x1000F340 (in SR_Scheduler with the colour of the selected header, cyan, propagated into
    // it): the colours of the selected and of the other tab headers.
    void SetColors(COLORREF clrSelected, COLORREF clrNormal)
    {
        m_clrSelected = clrSelected;
        m_clrNormal = clrNormal;
    }

    LRESULT OnPaint(WPARAM wParam, LPARAM lParam);          // 0x1000EC90 WM_PAINT
    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x1000F1C0 WM_SIZE
    LRESULT OnLButtonDown(WPARAM wParam, LPARAM lParam);    // 0x1000F1D0 WM_LBUTTONDOWN
    LRESULT OnEraseBkgnd(WPARAM wParam, LPARAM lParam);     // 0x1000F190 WM_ERASEBKGND

public:
    SMTabItemList   m_listTab;          // +70
    HDC             m_hMemDC;           // +7C
    HBITMAP         m_hMemBitmap;       // +80
    SM_TAB_ITEM*    m_pSelected;        // +84
    COLORREF        m_clrSelected;      // +88  yellow
    COLORREF        m_clrNormal;        // +8C  COLOR_BTNFACE
    int             m_nRows;            // +90  rows of headers (1)
    int             m_nFontSize;        // +94  points (8)
    std::string     m_strFontFace;      // +98  "Arial"
};

C_ASSERT(FIELD_OFFSET(CTabWindow, m_listTab) == 0x70);
C_ASSERT(FIELD_OFFSET(CTabWindow, m_pSelected) == 0x84);
C_ASSERT(FIELD_OFFSET(CTabWindow, m_nRows) == 0x90);
C_ASSERT(FIELD_OFFSET(CTabWindow, m_strFontFace) == 0x98);
C_ASSERT(sizeof(CTabWindow) == 0xB4);
