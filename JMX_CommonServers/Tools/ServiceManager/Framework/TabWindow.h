#pragma once

#include <windows.h>
#include <list>
#include <string>

#include "ServerFramework/WindowBase.h"
// SM_TAB_ITEM, SMTabItemList and SMC_TAB_STRIP_HEIGHT (shared with the 2010 tab window of
// Plugins\Common\TabWindow2010.h).
#include "Tools/ServiceManager/Framework/TabItem.h"

// The plugin tabs (vftable 0x496ACC, 144 bytes), the top pane of the frame window: a strip of
// tab headers drawn into a memory DC and the plugin windows below it, one shown at a time.
//
// The class is shared by the console and its plugins: SR_UserPunishment.dll (vftable 0x10078438,
// the pages "UserList" and "Punishment") and UserControl.dll (vftable 0x100700D4) link their own
// copy of the same code, with the window class "SMCTabWindow" registered in the plugin's module.
// The VAs below are the console's; the plugins' are in docsddress-map.tsv.
class CTabWindow : public ServerFramework::CWindowBase
{
public:
    // 0x44F540
    CTabWindow();
    // 0x44F5F0 (deleting 0x44F5D0): the tab items are not freed.
    virtual ~CTabWindow();

    // 0x44F650: the window "SMCTabWindow" (child of hParent), its handlers and a memory DC of
    // the screen width and the strip height.
    bool Create(HWND hParent, HINSTANCE hInstance);
    // 0x44FD30: a tab for the window (which becomes a child of the tab window); no tab is
    // selected afterwards.
    bool AddTab(const char* pszName, HWND hWnd);
    // 0x44FF50: moves every page below the strip and shows only the selected one.
    void LayoutTabs();
    // 0x44FE70: the tab whose header contains the point, NULL if none.
    SM_TAB_ITEM* HitTest(POINT pt);
    // 0x44F750: header rectangle of the tab at *pnX (text width + 12); advances *pnX.
    void MeasureTab(int* pnX, SM_TAB_ITEM* pTab, const RECT* pClient, int nBottom);
    // 0x44F7B0: the header of the tab into the memory DC (the selected one higher and in
    // m_clrSelected).
    void DrawTab(SM_TAB_ITEM* pTab, const RECT* pClient, int nBottom);
    // 0x44FBB0: frees the tab items (not called by the console).
    void DeleteTabs();
    // UserControl 0x1000BDF0 (the console does not call it): the colours of the selected and of
    // the other tab headers.
    void SetColors(COLORREF clrSelected, COLORREF clrNormal)
    {
        m_clrSelected = clrSelected;
        m_clrNormal = clrNormal;
    }

    LRESULT OnPaint(WPARAM wParam, LPARAM lParam);          // 0x44F950 WM_PAINT
    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x44FF00 WM_SIZE
    LRESULT OnLButtonDown(WPARAM wParam, LPARAM lParam);    // 0x44FF10 WM_LBUTTONDOWN
    LRESULT OnEraseBkgnd(WPARAM wParam, LPARAM lParam);     // 0x44FED0 WM_ERASEBKGND

public:
    SMTabItemList   m_listTab;          // +70
    HDC             m_hMemDC;           // +7C
    HBITMAP         m_hMemBitmap;       // +80
    SM_TAB_ITEM*    m_pSelected;        // +84
    COLORREF        m_clrSelected;      // +88  yellow
    COLORREF        m_clrNormal;        // +8C  COLOR_BTNFACE
};
