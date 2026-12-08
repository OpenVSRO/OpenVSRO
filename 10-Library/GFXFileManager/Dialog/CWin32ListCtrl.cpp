#include "CWin32ListCtrl.h"

#include <string.h>

#include "GFXFileManager/ILinkedList.h"
#include "GFXFileManager/ILinkedNode.h"

// CWin32ListCtrl.cpp: the owner-drawn report list view of the file dialog. Every row is an
// ILinkedList (the item's lParam) with one ILinkedNode per column; the list view asks for the texts
// (LPSTR_TEXTCALLBACK, OnGetDispInfo) and the dialog procedure routes WM_DRAWITEM / WM_NOTIFY here
// (OnMessage).

// The first-column colour of a directory row ("[name]").
static const COLORREF s_crListDirectoryText = 0x14C8;

// 0x1000FFCA (__stdcall): a rectangle with the pen and brush of a cell style, transparent
// background; the old GDI objects selected back and the new ones deleted.
static BOOL __stdcall DrawBox(HDC hdc, int nLeft, int nTop, int nRight, int nBottom, int nPenStyle,
                              COLORREF crPen, int nPenWidth, UINT nBrushStyle, COLORREF crBrush,
                              ULONG_PTR lHatch)
{
    HPEN hPen = CreatePen(nPenStyle, nPenWidth, crPen);
    LOGBRUSH logBrush;
    logBrush.lbColor = crBrush;
    logBrush.lbStyle = nBrushStyle;
    logBrush.lbHatch = lHatch;
    HBRUSH hBrush = CreateBrushIndirect(&logBrush);
    SetBkMode(hdc, TRANSPARENT);
    HGDIOBJ hOldPen = SelectObject(hdc, hPen);
    HGDIOBJ hOldBrush = SelectObject(hdc, hBrush);
    Rectangle(hdc, nLeft, nTop, nRight, nBottom);
    SelectObject(hdc, hOldPen);
    SelectObject(hdc, hOldBrush);
    DeleteObject(hBrush);
    return DeleteObject(hPen);
}

// DrawBox with the fields of a cell style.
static BOOL DrawCellBox(HDC hdc, const RECT& rc, const SListCellStyle& style)
{
    return DrawBox(hdc, rc.left, rc.top, rc.right, rc.bottom, style.nPenStyle, style.crPen,
                   style.nPenWidth, style.nBrushStyle, style.crBrush, style.lHatch);
}

// 0x1000FD8E
CWin32ListCtrl::CWin32ListCtrl()
    : m_hDlg(NULL), m_hList(NULL), m_wId(0), m_pRow(NULL), m_nColumns(0), m_nClickedItem(-1),
      m_nClickedSubItem(-1)
{
    m_styleNormal.nBrushStyle = BS_SOLID;
    m_styleNormal.crBrush = 0xFFFFFF;
    m_styleNormal.lHatch = 0;
    m_styleNormal.nPenStyle = PS_SOLID;
    m_styleNormal.crPen = 0x888888;
    m_styleNormal.nPenWidth = 0;

    m_styleClickedCell.nBrushStyle = BS_SOLID;
    m_styleClickedCell.crBrush = 0xCCCCCC;
    m_styleClickedCell.lHatch = 0;
    m_styleClickedCell.nPenStyle = PS_SOLID;
    m_styleClickedCell.crPen = 0x888888;
    m_styleClickedCell.nPenWidth = 0;

    m_styleClickedRow.nBrushStyle = BS_SOLID;
    m_styleClickedRow.crBrush = 0x777777;
    m_styleClickedRow.lHatch = 0;
    m_styleClickedRow.nPenStyle = PS_SOLID;
    m_styleClickedRow.crPen = 0x888888;
    m_styleClickedRow.nPenWidth = 0;
}

// 0x10010175 (scalar deleting destructor); body 0x1000FDF8
CWin32ListCtrl::~CWin32ListCtrl()
{
}

// 0x1000FDFF
BOOL CWin32ListCtrl::Attach(HWND hDlg, WORD wId)
{
    if (hDlg == NULL)
        return FALSE;
    m_wId = wId;
    m_hDlg = hDlg;
    m_hList = GetDlgItem(hDlg, wId);
    return TRUE;
}

// 0x1000FEA8
BOOL CWin32ListCtrl::InsertColumn(int nCol, const char* pszName, int cx, int nFmt)
{
    if (m_hList == NULL)
        return FALSE;
    LVCOLUMNA column;
    column.mask = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM;
    column.fmt = nFmt;
    column.cx = cx;
    column.pszText = const_cast<char*>(pszName);
    column.cchTextMax = 5;
    column.iSubItem = 0;
    SendMessageA(m_hList, LVM_INSERTCOLUMNA, nCol, (LPARAM)&column);
    ++m_nColumns;
    return TRUE;
}

// 0x1000FEFA
int CWin32ListCtrl::HitTest(int* pItem, int* pSubItem)
{
    DWORD dwPos = GetMessagePos();
    POINT pt;
    pt.x = LOWORD(dwPos);
    pt.y = HIWORD(dwPos);
    ScreenToClient(m_hList, &pt);

    LVHITTESTINFO hitInfo;
    hitInfo.pt = pt;
    int nResult = (int)SendMessageA(m_hList, LVM_SUBITEMHITTEST, 0, (LPARAM)&hitInfo);
    if (nResult == -1)
        return -1;
    *pItem = hitInfo.iItem;
    *pSubItem = hitInfo.iSubItem;
    return *pItem;
}

// 0x1000FF62: every row 20 pixels high (WM_MEASUREITEM of the owner-drawn list).
void CWin32ListCtrl::OnMeasureItem(MEASUREITEMSTRUCT* pItem)
{
    pItem->itemHeight = 20;
}

// 0x1000FF70
LRESULT CWin32ListCtrl::GetItemText(int nItem, int nSubItem, char* pszOut, int cchOut)
{
    LVITEMA item;
    item.iSubItem = nSubItem;
    item.pszText = pszOut;
    item.cchTextMax = cchOut;
    return SendMessageA(m_hList, LVM_GETITEMTEXTA, nItem, (LPARAM)&item);
}

// 0x1000FFA1
int CWin32ListCtrl::GetColumnImage(int nCol)
{
    LVCOLUMNA column;
    column.mask = LVCF_IMAGE;
    SendMessageA(m_hList, LVM_GETCOLUMNA, nCol, (LPARAM)&column);
    return column.iImage;
}

// 0x10010191
BOOL CWin32ListCtrl::OnGetDispInfo(NMLVDISPINFOA* pInfo)
{
    if (pInfo->item.mask & LVIF_TEXT)
    {
        ILinkedNode* pNode = NULL;
        ILinkedList::GetHead((ILinkedList*)pInfo->item.lParam, &pNode);
        if (pNode != NULL)
        {
            for (int nColumn = 0; nColumn != pInfo->item.iSubItem; ++nColumn)
            {
                ILinkedList::Next(&pNode);
                if (pNode == NULL)
                    return TRUE;
            }
            lstrcpyA(pInfo->item.pszText, pNode->m_pszName);
        }
    }
    return TRUE;
}

// 0x10010059
LRESULT CWin32ListCtrl::OnClick(NMHDR* /*pNotify*/)
{
    LRESULT nResult = HitTest(&m_nClickedItem, &m_nClickedSubItem);
    if (nResult == -1)
        return nResult;
    return InvalidateRect(m_hList, NULL, TRUE);
}

// 0x1001007F
LRESULT CWin32ListCtrl::OnDblClick(NMHDR* /*pNotify*/)
{
    LRESULT nResult = HitTest(&m_nClickedItem, &m_nClickedSubItem);
    if (nResult == -1)
        return nResult;
    return InvalidateRect(m_hList, NULL, TRUE);
}

// 0x10010202
BOOL CWin32ListCtrl::AddItem(const char* pszText)
{
    if (m_pRow == NULL)
        return FALSE;
    ILinkedNode* pNode = new ILinkedNode;
    pNode->SetName(pszText);
    m_pRow->Add(pNode);
    return TRUE;
}

// 0x10010247
RECT CWin32ListCtrl::GetCellRect(int nItem, int nSubItem, int nArea)
{
    RECT rcItem = { LVIR_BOUNDS, 0, 0, 0 };
    RECT rcIcon = { 0, 0, 0, 0 };
    RECT rcLabel = { 0, 0, 0, 0 };
    SendMessageA(m_hList, LVM_GETITEMRECT, nItem, (LPARAM)&rcItem);
    if (nArea == LVIR_ICON)
    {
        rcIcon.left = LVIR_ICON;
        SendMessageA(m_hList, LVM_GETITEMRECT, nItem, (LPARAM)&rcIcon);
    }
    if (nArea == LVIR_LABEL && GetColumnImage(nSubItem))
    {
        rcLabel.left = LVIR_LABEL;
        SendMessageA(m_hList, LVM_GETITEMRECT, nItem, (LPARAM)&rcLabel);
    }

    // x of the column = the widths of the columns before it.
    LVCOLUMNA column;
    column.mask = LVCF_WIDTH;
    int nColumnX = 0;
    int nColumnWidth = 0;
    for (int nCol = 0; nCol <= nSubItem; ++nCol)
    {
        if (nCol != 0)
        {
            SendMessageA(m_hList, LVM_GETCOLUMNA, nCol - 1, (LPARAM)&column);
            nColumnX += column.cx;
        }
        else
        {
            nColumnX = 0;
        }
        SendMessageA(m_hList, LVM_GETCOLUMNA, nCol, (LPARAM)&column);
        nColumnWidth = column.cx;
    }

    // Original: the icon / label rectangles are whole-row item coordinates added to the row's
    // left edge (they are 0 when not asked for).
    RECT rc = rcItem;
    rc.left = rcItem.left + nColumnX + rcLabel.left + rcIcon.left;
    if (nArea == LVIR_ICON)
        rc.right = rcItem.left + nColumnX + rcIcon.right;
    else
        rc.right = rcItem.left + nColumnX + nColumnWidth;
    return rc;
}

// 0x100103B5
BOOL CWin32ListCtrl::InsertItem(int nItem, const char* pszText)
{
    if (m_hList == NULL)
        return FALSE;
    m_pRow = new ILinkedList;
    ILinkedNode* pNode = new ILinkedNode;
    pNode->SetName(pszText);
    m_pRow->Add(pNode);

    LVITEMA item;
    item.mask = LVIF_TEXT | LVIF_PARAM;
    item.iItem = nItem;
    item.iSubItem = 0;
    item.pszText = LPSTR_TEXTCALLBACKA;
    item.iImage = 0;
    item.lParam = (LPARAM)m_pRow;
    SendMessageA(m_hList, LVM_INSERTITEMA, 0, (LPARAM)&item);
    return TRUE;
}

// 0x10010475
void CWin32ListCtrl::OnDrawItem(DRAWITEMSTRUCT* pItem)
{
    HDC hdc = pItem->hDC;
    char szText[200];
    LVITEMA item;

    for (int nColumn = 0; nColumn < m_nColumns; ++nColumn)
    {
        // The cell box: the clicked cell, the rest of the clicked row, or a normal cell.
        RECT rc = GetCellRect(pItem->itemID, nColumn, LVIR_BOUNDS);
        InflateRect(&rc, 1, 1);
        --rc.bottom;
        if (m_nClickedItem == (int)pItem->itemID)
        {
            if (m_nClickedSubItem == nColumn)
                DrawCellBox(hdc, rc, m_styleClickedCell);
            else
                DrawCellBox(hdc, rc, m_styleClickedRow);
        }
        else
        {
            DrawCellBox(hdc, rc, m_styleNormal);
        }

        if (GetColumnImage(nColumn))
        {
            // Original: LVM_GETITEMRECT is sent with the column index as the item, and the
            // final GetCellRect result is not used.
            rc.left = LVIR_LABEL;
            SendMessageA(pItem->hwndItem, LVM_GETITEMRECT, nColumn, (LPARAM)&rc);
            rc.left += 2;
            ++rc.top;
            item.iSubItem = nColumn;
            item.pszText = szText;
            item.cchTextMax = sizeof(szText);
            szText[0] = '\0';
            SendMessageA(m_hList, LVM_GETITEMTEXTA, pItem->itemID, (LPARAM)&item);
            DrawTextA(hdc, szText, (int)strlen(szText), &rc, DT_SINGLELINE | DT_VCENTER);
            rc = GetCellRect(pItem->itemID, nColumn, LVIR_BOUNDS);
        }
        else
        {
            rc = GetCellRect(pItem->itemID, nColumn, LVIR_BOUNDS);
            rc.left += 2;
            ++rc.top;
            item.iSubItem = nColumn;
            item.pszText = szText;
            item.cchTextMax = sizeof(szText);
            szText[0] = '\0';
            SendMessageA(m_hList, LVM_GETITEMTEXTA, pItem->itemID, (LPARAM)&item);

            // A directory ("[name]" in the first column) in its own colour; the size column
            // right aligned.
            bool bDirectory = szText[0] == '[' && nColumn == 0;
            COLORREF crOld = 0;
            if (bDirectory)
                crOld = SetTextColor(hdc, s_crListDirectoryText);
            UINT nFormat = nColumn == 1 ? DT_SINGLELINE | DT_VCENTER | DT_RIGHT
                                        : DT_SINGLELINE | DT_VCENTER;
            DrawTextA(hdc, szText, (int)strlen(szText), &rc, nFormat);
            if (bDirectory)
                SetTextColor(hdc, crOld);
        }
    }
}

// 0x100106E2
int CWin32ListCtrl::OnMessage(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (uMsg == WM_DRAWITEM)
    {
        if (wParam == m_wId)
            OnDrawItem((DRAWITEMSTRUCT*)lParam);
    }
    else if (uMsg == WM_NOTIFY && wParam == m_wId)
    {
        NMHDR* pNotify = (NMHDR*)lParam;
        switch (pNotify->code)
        {
        case LVN_GETDISPINFOA:
            OnGetDispInfo((NMLVDISPINFOA*)pNotify);
            break;
        case NM_DBLCLK:
            OnDblClick(pNotify);
            break;
        case NM_CLICK:
            OnClick(pNotify);
            break;
        }
    }
    return 0;
}

// 0x10010744
BOOL CWin32ListCtrl::DeleteAllItems()
{
    int nCount = (int)SendMessageA(m_hList, LVM_GETITEMCOUNT, 0, 0);
    if (nCount != 0)
    {
        for (int nItem = 0; nItem < nCount; ++nItem)
        {
            LVITEMA item;
            item.mask = LVIF_PARAM;
            item.iItem = nItem;
            item.iSubItem = 0;
            SendMessageA(m_hList, LVM_GETITEMA, 0, (LPARAM)&item);
            ILinkedList* pRow = (ILinkedList*)item.lParam;
            if (pRow != NULL)
                delete pRow;
        }
    }
    while (SendMessageA(m_hList, LVM_GETITEMCOUNT, 0, 0))
        SendMessageA(m_hList, LVM_DELETEITEM, 0, 0);
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    return TRUE;
}

// 0x100107E1
void CWin32ListCtrl::Reset()
{
    DeleteAllItems();
    while (SendMessageA(m_hList, LVM_DELETECOLUMN, 0, 0))
        ;
    m_nColumns = 0;
}
