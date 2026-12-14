#include "UserListWindow.h"

#include <commctrl.h>
#include <stdio.h>
#include <string.h>

#include "ServerFramework/Win32Dialog.h"
#include "UserControl.h"

using namespace ServerFramework;

// The name of a shard of the architecture (CERT_SHARD +4); an empty text for an unknown shard
// (the binary reads NULL + 4).
static const char* ShardName(CERT_SHARD* pShard)
{
    return pShard ? (const char*)pShard + 4 : "";
}

// Inlined in 0x10004530: the column of the list view (mask 0xF, left aligned).
static LRESULT InsertColumn(HWND hList, int nColumn, int nSubItem, int nWidth, const char* pszText)
{
    LVCOLUMNA column;
    memset(&column, 0, sizeof(column));
    column.mask = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM;
    column.fmt = LVCFMT_LEFT;
    column.cx = nWidth;
    column.pszText = (LPSTR)pszText;
    column.cchTextMax = (int)strlen(pszText) + 1;
    column.iSubItem = nSubItem;
    return SendMessageA(hList, LVM_INSERTCOLUMNA, nColumn, (LPARAM)&column);
}

// 0x10004460
CUserListWindow::CUserListWindow()
{
    m_nColumns = 0;
}

// 0x100044E0
CUserListWindow::~CUserListWindow()
{
}

// 0x10004530: the window is not a registered window object (no handlers).
bool CUserListWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    RECT rc;
    SetRect(&rc, 10, 40, 550, 500);
    m_hWnd = CreateWindowExA(WS_EX_CLIENTEDGE, "SysListView32", NULL,
                             WS_CHILD | WS_VISIBLE | LVS_REPORT, rc.left, rc.top,
                             rc.right - rc.left, rc.bottom - rc.top, hParent,
                             (HMENU)IDC_UC_USER_LIST, hInstance, NULL);
    if (!m_hWnd)
        return false;
    SendMessageA(m_hWnd, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FLATSB | LVS_EX_FULLROWSELECT | LVS_EX_HEADERDRAGDROP);
    // The insertion positions skip one each time (1, 3, 5, ...); the columns keep their order.
    InsertColumn(m_hWnd, 1, 0, 70, "Index[jid]");
    InsertColumn(m_hWnd, 3, 2, 150, "UserID");
    InsertColumn(m_hWnd, 5, 4, 80, "Content");
    InsertColumn(m_hWnd, 7, 6, 80, "Shard");
    InsertColumn(m_hWnd, 9, 8, 150, "LoginTime");
    InsertColumn(m_hWnd, 11, 10, 150, "IP");
    InsertColumn(m_hWnd, 13, 12, 150, "UserGrade");
    m_nColumns = 7;
    CWin32Dialog::SetLocaleFont(m_hWnd, 11);
    return true;
}

// 0x10004880
LRESULT CUserListWindow::DeleteAllItems()
{
    return SendMessageA(m_hWnd, LVM_DELETEALLITEMS, 0, 0);
}

// 0x100048A0: the item and the text buffer are static (0x101456C8, 255 bytes after it).
LRESULT CUserListWindow::AddUser(UC_CONTENT_USER* pUser)
{
    static LVITEMA s_item;
    static char s_szText[255];

    memset(&s_item, 0, sizeof(s_item));
    s_item.mask = LVIF_TEXT | LVIF_PARAM;
    s_item.pszText = (LPSTR)pUser->strUserID.c_str();
    s_item.cchTextMax = (int)pUser->strUserID.size();
    s_item.lParam = (LPARAM)pUser;
    s_item.iItem = (int)SendMessageA(m_hWnd, LVM_GETITEMCOUNT, 0, 0);
    int nItem = (int)SendMessageA(m_hWnd, LVM_INSERTITEMA, 0, (LPARAM)&s_item);

    sprintf_s(s_szText, sizeof(s_szText), "%d", pUser->dwJID);
    s_item.mask = LVIF_TEXT;
    s_item.iItem = nItem;
    s_item.iSubItem = 0;
    s_item.pszText = s_szText;
    s_item.cchTextMax = lstrlenA(s_szText);
    SendMessageA(m_hWnd, LVM_SETITEMA, 0, (LPARAM)&s_item);

    s_item.mask = LVIF_TEXT;
    s_item.iItem = nItem;
    s_item.iSubItem = 1;
    s_item.pszText = (LPSTR)pUser->strUserID.c_str();
    s_item.cchTextMax = (int)pUser->strUserID.size();
    SendMessageA(m_hWnd, LVM_SETITEMA, 0, (LPARAM)&s_item);

    // An unknown content or shard shows an empty text (the binary dereferences NULL).
    CERT_CONTENT* pContent = g_pSMArch->FindContent(pUser->byContentID);
    const char* pszContent = pContent ? pContent->szName : "";
    s_item.mask = LVIF_TEXT;
    s_item.iItem = nItem;
    s_item.iSubItem = 2;
    s_item.pszText = (LPSTR)pszContent;
    s_item.cchTextMax = (int)strlen(pszContent);
    SendMessageA(m_hWnd, LVM_SETITEMA, 0, (LPARAM)&s_item);

    const char* pszShard = ShardName(g_pSMArch->FindShard(pUser->wShardID));
    s_item.mask = LVIF_TEXT;
    s_item.iItem = nItem;
    s_item.iSubItem = 3;
    s_item.pszText = (LPSTR)pszShard;
    s_item.cchTextMax = (int)strlen(pszShard);
    SendMessageA(m_hWnd, LVM_SETITEMA, 0, (LPARAM)&s_item);

    // Twelve-hour clock: 12:xx stays 12 and is "PM".
    int nHour = pUser->stLogin.wHour;
    if (nHour > 12)
        nHour -= 12;
    sprintf_s(s_szText, sizeof(s_szText), "%04d-%02d-%02d %s %02d:%02d:%02d",
              pUser->stLogin.wYear, pUser->stLogin.wMonth, pUser->stLogin.wDay,
              pUser->stLogin.wHour < 12 ? "AM" : "PM", nHour, pUser->stLogin.wMinute,
              pUser->stLogin.wSecond);
    s_item.mask = LVIF_TEXT;
    s_item.iItem = nItem;
    s_item.iSubItem = 4;
    s_item.pszText = s_szText;
    s_item.cchTextMax = 4;
    SendMessageA(m_hWnd, LVM_SETITEMA, 0, (LPARAM)&s_item);

    const BYTE* pbyIP = (const BYTE*)&pUser->dwIP;
    sprintf_s(s_szText, sizeof(s_szText), "%d.%d.%d.%d", pbyIP[0], pbyIP[1], pbyIP[2], pbyIP[3]);
    s_item.mask = LVIF_TEXT;
    s_item.iItem = nItem;
    s_item.iSubItem = 5;
    s_item.pszText = s_szText;
    s_item.cchTextMax = 4;
    SendMessageA(m_hWnd, LVM_SETITEMA, 0, (LPARAM)&s_item);

    switch (pUser->byIPType)
    {
    case 0:
        strcpy_s(s_szText, sizeof(s_szText), "invalid");
        break;
    case 1:
        strcpy_s(s_szText, sizeof(s_szText), "official");
        break;
    case 2:
        strcpy_s(s_szText, sizeof(s_szText), "charged");
        break;
    case 3:
        strcpy_s(s_szText, sizeof(s_szText), "franchised (pcbang)");
        break;
    case 4:
        strcpy_s(s_szText, sizeof(s_szText), "gratis (free)");
        break;
    default:
        strcpy_s(s_szText, sizeof(s_szText), "unknown T_T");
        break;
    }
    s_item.mask = LVIF_TEXT;
    s_item.iItem = nItem;
    s_item.iSubItem = 6;
    s_item.pszText = s_szText;
    s_item.cchTextMax = 4;
    return SendMessageA(m_hWnd, LVM_SETITEMA, 0, (LPARAM)&s_item);
}
