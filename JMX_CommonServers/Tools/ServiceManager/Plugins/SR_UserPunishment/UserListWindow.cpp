#include "UserListWindow.h"

#include <commctrl.h>
#include <stdio.h>
#include <string.h>
#include <string>

#include "BSLib/Util/DateTimeUtil.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "ServerFramework/Win32PopupMenu.h"
#include "PunishmentUtil.h"
#include "SR_UserPunishment.h"
#include "resource.h"

using namespace ServerFramework;

// The list columns.
enum
{
    UL_COLUMN_STATUS,
    UL_COLUMN_USER_JID,
    UL_COLUMN_USER_ID,
    UL_COLUMN_BLOCK_TYPE,
    UL_COLUMN_TIME_BEGIN,
    UL_COLUMN_TIME_END,
};

// Commands of the list's popup menu (CopyToClipboard modes).
enum
{
    UL_COPY_ALL         = 0,
    UL_COPY_SELECTED    = 1,
    UL_COPY_USER_ID     = 2,
};

// The sort argument of OnNotify (two DWORDs on its stack).
struct UL_SORT_PARAM
{
    HWND    hList;
    int     nColumn;
};

// The status text of an account row.
static const char* AccountStatus(const UP_CONTENT_ACCOUNT* pAccount, BYTE byQuery,
                                 bool bClipboard)
{
    if (!pAccount->byBlockType)
        return bClipboard ? "Normal\t" : "normal";
    if (byQuery == UP_ACCOUNT_QUERY_EXPIRED)
        return bClipboard ? "expired\t" : "expired";
    return bClipboard ? "blocked\t" : "blocked";
}

// Inlined in CopyToClipboard: a row as a text line (status, JID, user ID and, when blocked, the
// type and the times).
static void AppendAccountLine(std::string& strText, const UP_CONTENT_ACCOUNT* pAccount,
                              BYTE byQuery)
{
    char szText[MAX_PATH];
    strText.append(AccountStatus(pAccount, byQuery, true));
    sprintf_s(szText, MAX_PATH, "%d", pAccount->dwJID);
    strText.append(szText, strlen(szText));
    strText.append("\t", 1);
    strText.append(pAccount->szUserID, strlen(pAccount->szUserID));
    strText.append("\t", 1);
    if (pAccount->byBlockType)
    {
        const char* pszType = Punishment_GetTypeName(pAccount->byBlockType);
        strText.append(pszType, strlen(pszType));
        strText.append("\t", 1);
        strText.append(Timestamp_Format(&pAccount->timeBegin), 0, std::string::npos);
        strText.append("\t", 1);
        strText.append(Timestamp_Format(&pAccount->timeEnd), 0, std::string::npos);
    }
    else
    {
        strText.append("\t\t", 2);
    }
    strText.append("\r\n", 2);
}

// 0x10009E60
CUserListWindow::CUserListWindow()
{
    memset(m_aHandler, 0, sizeof(m_aHandler));
    m_aHandler[UP_OP_QUERY_ACCOUNT_ACK] = &CUserListWindow::OnQueryAccountAck;
}

// 0x10009F10: the accounts are not freed.
CUserListWindow::~CUserListWindow()
{
}

// 0x10009F80
bool CUserListWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_USERLIST, hParent))
        return false;
    m_hList = GetItem(IDC_UL_LIST);
    // The list follows every border, "Query More" the left and the bottom.
    AddAnchor(m_hList, 0xF);
    AddAnchor(GetItem(IDC_UL_QUERY_MORE), 9);
    SendMessageA(m_hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    InsertMsgHandler(WM_SIZE, &CUserListWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CUserListWindow::OnNotify);
    InsertCommandHandler(IDC_QUERY, &CUserListWindow::OnQuery);
    InsertCommandHandler(IDC_UL_QUERY_BLOCKED, &CUserListWindow::OnQueryBlocked);
    InsertCommandHandler(IDC_UL_COPY, &CUserListWindow::OnCopy);
    InsertCommandHandler(IDC_UL_QUERY_EXPIRED, &CUserListWindow::OnQueryExpired);
    ListView_InsertColumnA_2(m_hList, UL_COLUMN_STATUS, "Status", 60, 0);
    ListView_InsertColumnA_2(m_hList, UL_COLUMN_USER_JID, "UserJID", 60, 0);
    ListView_InsertColumnA_2(m_hList, UL_COLUMN_USER_ID, "UserID", 150, 0);
    ListView_InsertColumnA_2(m_hList, UL_COLUMN_BLOCK_TYPE, "BlockType", 100, 0);
    ListView_InsertColumnA_2(m_hList, UL_COLUMN_TIME_BEGIN, "timeBegin", 250, 0);
    ListView_InsertColumnA_2(m_hList, UL_COLUMN_TIME_END, "timeEnd", 250, 0);
    // "Query More" is never enabled.
    EnableItem(IDC_UL_QUERY_MORE, false);
    return true;
}

// 0x1000A1B0
bool CUserListWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
    {
        PFN_UP_USERLIST_HANDLER pfnHandler = m_aHandler[pMsg->GetOpcode()];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(pMsg, pMassive);
        return true;
    }
    if (pMassive)
    {
        PFN_UP_USERLIST_HANDLER pfnHandler = m_aHandler[pMassive->m_wOpcode];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(NULL, pMassive);
    }
    return true;
}

// 0x1000A110
LRESULT CUserListWindow::ClearAccounts()
{
    for (UPContentAccountList::iterator it = m_listAccount.begin(); it != m_listAccount.end();
         ++it)
    {
        delete *it;
    }
    m_listAccount.clear();
    return SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
}

void CUserListWindow::SendQuery(BYTE byQuery)
{
    EnableItem(IDC_UL_USER_ID, false);
    EnableItem(IDC_QUERY, false);
    EnableItem(IDC_UL_QUERY_BLOCKED, false);
    EnableItem(IDC_UL_QUERY_EXPIRED, false);
    CMsg* pMsg = g_pSMNet->AllocMsg(UP_OP_QUERY_ACCOUNT_REQ);
    *pMsg << byQuery;
    g_pSMNet->SendMsg(pMsg);
}

// 0x1000A200: the accounts whose ID matches the text (0x7405 {1, ID}).
LRESULT CUserListWindow::OnQuery(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    std::string strUserID = GetItemText(IDC_UL_USER_ID);
    if (strUserID.size() == 0)
    {
        SMLog(SM_LOG_WARNING, "pleaze type query string");
        return 0;
    }
    if (strUserID.size() > UP_USER_ID_MAX)
    {
        SMLog(SM_LOG_WARNING, "user id is under 128 bytes");
        return 0;
    }
    EnableItem(IDC_UL_USER_ID, false);
    EnableItem(IDC_QUERY, false);
    EnableItem(IDC_UL_QUERY_BLOCKED, false);
    EnableItem(IDC_UL_QUERY_EXPIRED, false);
    CMsg* pMsg = g_pSMNet->AllocMsg(UP_OP_QUERY_ACCOUNT_REQ);
    BYTE byQuery = UP_ACCOUNT_QUERY_BY_ID;
    *pMsg << byQuery;
    *pMsg << strUserID.c_str();
    g_pSMNet->SendMsg(pMsg);
    m_byQuery = UP_ACCOUNT_QUERY_BY_ID;
    return 0;
}

// 0x1000A3B0
LRESULT CUserListWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LayoutAnchors();
    return 0;
}

// 0x1000A3C0
void CUserListWindow::OnQueryAccountAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    EnableItem(IDC_UL_USER_ID, true);
    EnableItem(IDC_QUERY, true);
    EnableItem(IDC_UL_QUERY_BLOCKED, true);
    EnableItem(IDC_UL_QUERY_EXPIRED, true);
    BYTE byResult;
    pMassive->Read(&byResult, 1);
    if (byResult != 1)
    {
        SMLog(SM_LOG_WARNING, "query content user account failed..");
        return;
    }
    ClearAccounts();

    BYTE byMore;
    pMassive->Read(&byMore, 1);
    while (byMore)
    {
        UP_CONTENT_ACCOUNT* pAccount = (UP_CONTENT_ACCOUNT*)operator new(sizeof(UP_CONTENT_ACCOUNT));
        pMassive->Read(pAccount, sizeof(UP_CONTENT_ACCOUNT));
        pMassive->Read(&byMore, 1);
        m_listAccount.push_back(pAccount);

        int nItem = (int)ListView_AppendItemText(m_hList, pAccount->szUserID, (LPARAM)pAccount);
        ListView_SetItemTextF(m_hList, nItem, UL_COLUMN_STATUS,
                              AccountStatus(pAccount, m_byQuery, false));
        ListView_SetItemTextF(m_hList, nItem, UL_COLUMN_USER_JID, "%d", pAccount->dwJID);
        // The texts go through "%s" (the binary passes them as the format).
        ListView_SetItemTextF(m_hList, nItem, UL_COLUMN_USER_ID, "%s", pAccount->szUserID);
        if (pAccount->byBlockType)
        {
            ListView_SetItemTextF(m_hList, nItem, UL_COLUMN_BLOCK_TYPE,
                                  Punishment_GetTypeName(pAccount->byBlockType));
            SYSTEMTIME st;
            Timestamp_ToSystemTime(&st, &pAccount->timeBegin);
            ListView_SetItemTextF(m_hList, nItem, UL_COLUMN_TIME_BEGIN, "%s",
                                  Time_FormatLocalDateTime(&st).c_str());
            Timestamp_ToSystemTime(&st, &pAccount->timeEnd);
            ListView_SetItemTextF(m_hList, nItem, UL_COLUMN_TIME_END, "%s",
                                  Time_FormatLocalDateTime(&st).c_str());
        }
    }
    SMLog(SM_LOG_NOTIFY, "^2%d^0 user queried", (int)m_listAccount.size());
    if (m_listAccount.size() == 100)
        SMLog(SM_LOG_WARNING, "query result is limited to 100");
}

// 0x1000A7E0: the blocked accounts (0x7405 {2}).
LRESULT CUserListWindow::OnQueryBlocked(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    SendQuery(UP_ACCOUNT_QUERY_BLOCKED);
    m_byQuery = UP_ACCOUNT_QUERY_BLOCKED;
    return 0;
}

// 0x1000A870: the accounts whose block expired (0x7405 {3}).
LRESULT CUserListWindow::OnQueryExpired(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    SendQuery(UP_ACCOUNT_QUERY_EXPIRED);
    m_byQuery = UP_ACCOUNT_QUERY_EXPIRED;
    return 0;
}

// 0x1000A900
LRESULT CUserListWindow::OnCopy(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    CopyToClipboard(UL_COPY_ALL);
    return 0;
}

// 0x1000A910
LRESULT CUserListWindow::CopyToClipboard(int nMode)
{
    std::string strText;
    if (nMode == UL_COPY_ALL)
    {
        strText.assign("Status\tUserJID\tUserID\tBlockType\ttimeBegin\ttimeEnd\r\n");
        for (UPContentAccountList::iterator it = m_listAccount.begin();
             it != m_listAccount.end(); ++it)
        {
            AppendAccountLine(strText, *it, m_byQuery);
        }
    }
    else if (nMode == UL_COPY_SELECTED)
    {
        strText.assign("Status\tUserJID\tUserID\tBlockType\ttimeBegin\ttimeEnd\r\n");
        // Item -1 (no selected row) is tested before the loop, here and below (the binary reads
        // its NULL row first).
        int nItem = (int)ListView_GetFirstSelectedItem(m_hList);
        while (nItem != -1)
        {
            AppendAccountLine(strText,
                              (UP_CONTENT_ACCOUNT*)ListView_GetItemParam(m_hList, nItem),
                              m_byQuery);
            nItem = (int)SendMessageA(m_hList, LVM_GETNEXTITEM, nItem, LVNI_SELECTED);
        }
    }
    else if (nMode == UL_COPY_USER_ID)
    {
        int nItem = (int)ListView_GetFirstSelectedItem(m_hList);
        while (nItem != -1)
        {
            const char* pszUserID =
                ((UP_CONTENT_ACCOUNT*)ListView_GetItemParam(m_hList, nItem))->szUserID;
            strText.append(pszUserID, strlen(pszUserID));
            strText.append("\r\n", 2);
            nItem = (int)SendMessageA(m_hList, LVM_GETNEXTITEM, nItem, LVNI_SELECTED);
        }
    }
    Clipboard_SetText(strText.c_str());
    return 0;
}

// 0x1000AFD0: lParam1 and lParam2 are item indices (LVM_SORTITEMSEX). Columns 1 (JID), 2 (user
// ID), 3 (block type), 4 and 5 (times); the others leave the order.
int CALLBACK CUserListWindow::CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
    const UL_SORT_PARAM* pSort = (const UL_SORT_PARAM*)lParamSort;
    const UP_CONTENT_ACCOUNT* p1 = (UP_CONTENT_ACCOUNT*)ListView_GetItemParam(pSort->hList,
                                                                             (int)lParam1);
    const UP_CONTENT_ACCOUNT* p2 = (UP_CONTENT_ACCOUNT*)ListView_GetItemParam(pSort->hList,
                                                                             (int)lParam2);
    switch (pSort->nColumn)
    {
    case UL_COLUMN_USER_JID:
        if (p1->dwJID > p2->dwJID)
            return 1;
        if (p1->dwJID < p2->dwJID)
            return -1;
        return 0;
    case UL_COLUMN_USER_ID:
        return strcmp(p1->szUserID, p2->szUserID);
    case UL_COLUMN_BLOCK_TYPE:
        if (p1->byBlockType > p2->byBlockType)
            return 1;
        if (p1->byBlockType < p2->byBlockType)
            return -1;
        return 0;
    case UL_COLUMN_TIME_BEGIN:
    case UL_COLUMN_TIME_END:
    {
        SYSTEMTIME st;
        const TIMESTAMP_STRUCT* pTime1 =
            pSort->nColumn == UL_COLUMN_TIME_BEGIN ? &p1->timeBegin : &p1->timeEnd;
        const TIMESTAMP_STRUCT* pTime2 =
            pSort->nColumn == UL_COLUMN_TIME_BEGIN ? &p2->timeBegin : &p2->timeEnd;
        CDateTime dt1(*Timestamp_ToSystemTime(&st, pTime1), -1);
        CDateTime dt2(*Timestamp_ToSystemTime(&st, pTime2), -1);
        if (dt1 > dt2)
            return 1;
        if (dt1 < dt2)
            return -1;
        return 0;
    }
    }
    return 0;
}

// 0x1000B220: a column click sorts the list by it; a right click opens the copy menu.
LRESULT CUserListWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    if (wParam != IDC_UL_LIST)
        return 0;
    NMHDR* pHeader = (NMHDR*)lParam;
    if (pHeader->code == LVN_COLUMNCLICK)
    {
        UL_SORT_PARAM sort;
        sort.hList = m_hList;
        sort.nColumn = ((NMLISTVIEW*)lParam)->iSubItem;
        SendMessageA(sort.hList, LVM_SORTITEMSEX, (WPARAM)&sort,
                     (LPARAM)&CUserListWindow::CompareItems);
    }
    else if (pHeader->code == NM_RCLICK)
    {
        CWin32Control_PopupMenu menu;
        menu.AppendItemF(0, UL_COPY_SELECTED, "Copy SelectedItem (All Field) To Clipboard");
        menu.AppendItemF(0, UL_COPY_USER_ID, "Copy SelectedItem (UserID) To Clipboard");
        switch (menu.TrackAtCursor(m_hWnd))
        {
        case UL_COPY_SELECTED:
            CopyToClipboard(UL_COPY_SELECTED);
            break;
        case UL_COPY_USER_ID:
            CopyToClipboard(UL_COPY_USER_ID);
            break;
        }
    }
    return 0;
}
