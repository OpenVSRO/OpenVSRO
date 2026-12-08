#pragma once

#include <windows.h>
#include <commctrl.h>

#include "SListCellStyle.h"

class ILinkedList;

// CWin32ListCtrl.h: CWin32ListCtrl (RTTI .?AVCWin32ListCtrl@@, vftable 0x10032D94, 4 slots, 0x68
// bytes), an owner-drawn report list view of a dialog (the file dialog's list, IDC 1000). Rows are
// ILinkedList objects (item lParam, texts through LPSTR_TEXTCALLBACK); the dialog procedure routes
// WM_DRAWITEM / WM_NOTIFY to OnMessage. Only the message constants of commctrl.h are used (the DLL
// does not import comctl32: the host process registers the list view class).

class CWin32ListCtrl
{
public:
    // 0x1000FD8E: the three cell styles (normal: white brush, 0x888888 pen; clicked cell: 0xCCCCCC
    // brush; clicked row: 0x777777 brush), no clicked item.
    CWin32ListCtrl();

    // 0x10010191 (slot 0, LVN_GETDISPINFO): LVIF_TEXT: the text of node iSubItem of the row's
    // ILinkedList (item lParam). Returns TRUE.
    virtual BOOL OnGetDispInfo(NMLVDISPINFOA* pInfo);
    // 0x10010059 (slot 1, NM_CLICK): HitTest into m_nClickedItem / m_nClickedSubItem, repaint.
    virtual LRESULT OnClick(NMHDR* pNotify);
    // 0x1001007F (slot 2, NM_DBLCLK): as OnClick.
    virtual LRESULT OnDblClick(NMHDR* pNotify);
    // 0x10010175 (scalar deleting destructor, slot 3); body 0x1000FDF8 (vftable only).
    virtual ~CWin32ListCtrl();

    // 0x1000FDFF: m_hDlg, m_wId, m_hList = GetDlgItem(hDlg, wId); FALSE for a NULL hDlg.
    BOOL Attach(HWND hDlg, WORD wId);
    // 0x1000FEA8: LVM_INSERTCOLUMNA (text, width, format); m_nColumns + 1.
    BOOL InsertColumn(int nCol, const char* pszName, int cx, int nFmt);
    // 0x1000FEFA: LVM_SUBITEMHITTEST at the last message position; the item (or -1), *pItem /
    // *pSubItem set when one was hit.
    int HitTest(int* pItem, int* pSubItem);
    // 0x1000FF62 (WM_MEASUREITEM; the dialog procedure calls it on g_FMFile): row height 20.
    void OnMeasureItem(MEASUREITEMSTRUCT* pItem);
    // 0x1000FF70: LVM_GETITEMTEXTA.
    LRESULT GetItemText(int nItem, int nSubItem, char* pszOut, int cchOut);
    // 0x1000FFA1: LVM_GETCOLUMNA with LVCF_IMAGE: iImage of column nCol.
    int GetColumnImage(int nCol);
    // 0x10010202: a node with pszText appended to the last inserted row (m_pRow); FALSE without
    // a row.
    BOOL AddItem(const char* pszText);
    // 0x10010247: the rectangle of cell (nItem, nSubItem) from LVM_GETITEMRECT and the column
    // widths (nArea: the LVIR_* code: 1 = icon, 2 = label when the column has an image).
    RECT GetCellRect(int nItem, int nSubItem, int nArea);
    // 0x100103B5: a new row ILinkedList with pszText as its first node, LVM_INSERTITEMA
    // (LPSTR_TEXTCALLBACK, lParam = the list); m_pRow = the list.
    BOOL InsertItem(int nItem, const char* pszText);
    // 0x10010475 (WM_DRAWITEM): every cell boxed by its state (DrawBox) and its text drawn; a
    // first column text starting with '[' (a directory) in colour 0x14C8.
    void OnDrawItem(DRAWITEMSTRUCT* pItem);
    // 0x100106E2: WM_DRAWITEM / WM_NOTIFY of this control (wParam == m_wId) to OnDrawItem /
    // slots 0-2 (LVN_GETDISPINFOA, NM_DBLCLK, NM_CLICK). Returns 0.
    int OnMessage(UINT uMsg, WPARAM wParam, LPARAM lParam);
    // 0x10010744: every row's ILinkedList deleted, LVM_DELETEITEM until empty, LVM_DELETEALLITEMS.
    BOOL DeleteAllItems();
    // 0x100107E1: DeleteAllItems, every column deleted, m_nColumns = 0.
    void Reset();

public:
    HWND            m_hDlg;             // +04
    HWND            m_hList;            // +08
    WORD            m_wId;              // +0C control id
    ILinkedList*    m_pRow;             // +10 the row InsertItem created last
    int             m_nColumns;         // +14
    SListCellStyle  m_styleNormal;      // +18
    int             m_nClickedItem;     // +30 -1 = none
    int             m_nClickedSubItem;  // +34 -1 = none
    SListCellStyle  m_styleClickedCell; // +38 the clicked cell
    SListCellStyle  m_styleClickedRow;  // +50 the other cells of the clicked row
};

C_ASSERT(FIELD_OFFSET(CWin32ListCtrl, m_hDlg) == 4);
C_ASSERT(FIELD_OFFSET(CWin32ListCtrl, m_wId) == 0xC);
C_ASSERT(FIELD_OFFSET(CWin32ListCtrl, m_pRow) == 0x10);
C_ASSERT(FIELD_OFFSET(CWin32ListCtrl, m_styleNormal) == 0x18);
C_ASSERT(FIELD_OFFSET(CWin32ListCtrl, m_nClickedItem) == 0x30);
C_ASSERT(FIELD_OFFSET(CWin32ListCtrl, m_styleClickedCell) == 0x38);
C_ASSERT(FIELD_OFFSET(CWin32ListCtrl, m_styleClickedRow) == 0x50);
C_ASSERT(sizeof(CWin32ListCtrl) == 0x68);
