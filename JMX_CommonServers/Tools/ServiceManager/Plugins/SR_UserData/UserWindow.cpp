#include "UserWindow.h"

#include <commctrl.h>
#include <stdio.h>
#include <string.h>
#include <string>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "ServerFramework/Win32PopupMenu.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "UserDataUtil.h"

using namespace ServerFramework;

// Controls of the dialog 101 ("Query By JID", 1055, has no handler).
enum
{
    UW_QUERY_STRING         = 1044,
    UW_QUERY_BY_CHARNAME    = 1049,
    UW_LIST                 = 1050,
    UW_QUERY_BY_USERID      = 1051,
    UW_QUERY_BY_NICKNAME    = 1052,
    UW_COPY                 = 1053,
    UW_CLEAR                = 1054,
};

// Query types of the request 0x4008.
enum
{
    UW_QUERY_TYPE_USERID    = 1,
    UW_QUERY_TYPE_CHARNAME  = 2,
    UW_QUERY_TYPE_NICKNAME  = 3,
};

// 0x1001C370
CUserWindow::CUserWindow()
{
}

// 0x1001C400
CUserWindow::~CUserWindow()
{
}

// 0x1001C470
bool CUserWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, 101, pParent))
        return false;

    m_hList = GetItem(UW_LIST);
    SendMessageA(m_hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    AddAnchor(m_hList, 0xF);
    InsertMsgHandler(WM_SIZE, &CUserWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CUserWindow::OnNotify);
    InsertCommandHandler(UW_QUERY_BY_CHARNAME, &CUserWindow::OnQueryByCharName);
    InsertCommandHandler(UW_QUERY_BY_USERID, &CUserWindow::OnQueryByUserID);
    InsertCommandHandler(UW_COPY, &CUserWindow::OnCopy);
    InsertCommandHandler(UW_CLEAR, &CUserWindow::OnClear);
    InsertCommandHandler(UW_QUERY_BY_NICKNAME, &CUserWindow::OnQueryByNickName);
    ListView_InsertColumnA_2(m_hList, 0, "Shard", 150, 0);
    ListView_InsertColumnA_2(m_hList, 1, "UserID", 150, 0);
    ListView_InsertColumnA_2(m_hList, 2, "CharID", 150, 0);
    m_nShardCount = (DWORD)g_pSMArch->GetShardList()->size();
    m_bQueried = 0;
    return true;
}

// 0x1001C590
void CUserWindow::Clear()
{
    ClearUsers();
}

// 0x1001C5A0
LRESULT CUserWindow::OnSize(WPARAM wParam, LPARAM lParam)
{
    LayoutAnchors();
    return 0;
}

// 0x1001C5B0
void CUserWindow::QueryAll(BYTE byType, const std::string& strQuery)
{
    m_bQueried = 1;
    CertShardList* pShards = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShards->begin(); it != pShards->end(); ++it)
    {
        CERT_SHARD* pShard = *it;
        CMsg* pMsg = g_pSMNet->AllocMsg(UD_RELAY);
        WORD wOpcode = UD_USER_REQUEST;
        *pMsg << pShard->wManagerID << wOpcode << byType << strQuery.c_str();
        g_pSMNet->SendMsg(pMsg);
    }
    // The rows of the previous queries are freed with the list (the original only empties the
    // list view: "CopyToClipboard" copied them with the new ones until "Clear").
    ClearUsers();
    m_bQueried = 1;
}

// 0x1001C850
LRESULT CUserWindow::OnQueryByNickName(WPARAM wParam, LPARAM lParam)
{
    std::string strQuery = GetItemText(UW_QUERY_STRING);
    if (strQuery.size() == 0)
    {
        SMLog(SM_LOG_WARNING, "please type NickName");
        return 0;
    }
    if (strQuery.size() > 0x20)
    {
        SMLog(SM_LOG_WARNING, "nick name is under %d bytes", 0x20);
        return 0;
    }
    if (strQuery.find('%') != std::string::npos)
    {
        SMLog(SM_LOG_WARNING, "Wild card does not acceptable for nickname.");
        return 0;
    }
    QueryAll(UW_QUERY_TYPE_NICKNAME, strQuery);
    EnableItem(UW_QUERY_BY_CHARNAME, false);
    EnableItem(UW_QUERY_BY_USERID, false);
    EnableItem(UW_QUERY_BY_NICKNAME, false);
    return 0;
}

// 0x1001C9B0: a "%" (the wildcard) needs three characters before it and is doubled.
LRESULT CUserWindow::OnQueryByCharName(WPARAM wParam, LPARAM lParam)
{
    std::string strQuery = GetItemText(UW_QUERY_STRING);
    if (strQuery.size() == 0)
    {
        SMLog(SM_LOG_WARNING, "please type CharName");
        return 0;
    }
    if (strQuery.size() > 0x20)
    {
        SMLog(SM_LOG_WARNING, "character name is under %d bytes", 0x20);
        return 0;
    }
    int nPos = (int)strQuery.find('%');
    if (nPos != -1)
    {
        if (nPos < 3)
        {
            SMLog(SM_LOG_WARNING, "At least 3 characters needed for use of Percent Wildcard!");
            return 0;
        }
        strQuery.insert(nPos, 1, '%');
    }
    QueryAll(UW_QUERY_TYPE_CHARNAME, strQuery);
    EnableItem(UW_QUERY_BY_CHARNAME, false);
    EnableItem(UW_QUERY_BY_USERID, false);
    EnableItem(UW_QUERY_BY_NICKNAME, false);
    return 0;
}

// 0x1001CB30: as the character name, without the length check and without blanks.
LRESULT CUserWindow::OnQueryByUserID(WPARAM wParam, LPARAM lParam)
{
    std::string strQuery = GetItemText(UW_QUERY_STRING);
    if (strQuery.size() == 0)
    {
        SMLog(SM_LOG_WARNING, "please type UserID");
        return 0;
    }
    if (strQuery.find(' ') != std::string::npos)
    {
        SMLog(SM_LOG_WARNING, "Invalid UserID, Check blank");
        return 0;
    }
    int nPos = (int)strQuery.find('%');
    if (nPos != -1)
    {
        if (nPos < 3)
        {
            SMLog(SM_LOG_WARNING, "At least 3 characters needed for use of Percent Wildcard!");
            return 0;
        }
        strQuery.insert(nPos, 1, '%');
    }
    QueryAll(UW_QUERY_TYPE_USERID, strQuery);
    EnableItem(UW_QUERY_BY_CHARNAME, false);
    EnableItem(UW_QUERY_BY_USERID, false);
    EnableItem(UW_QUERY_BY_NICKNAME, false);
    return 0;
}

// 0x1001CCB0
void CUserWindow::AddUserRow(UD_USER_ROW* pRow)
{
    int nItem = (int)ListView_AppendItemText(m_hList, pRow->szUserID, (LPARAM)pRow);
    CERT_SHARD* pShard = g_pSMArch->FindShard(pRow->wShardID);
    if (pShard)
        ListView_SetItemTextF(m_hList, nItem, 0, "%s", pShard->szName);
    else
        ListView_SetItemTextF(m_hList, nItem, 0, "Unknown(%d)", pRow->wShardID);
    ListView_SetItemTextF(m_hList, nItem, 1, "%s", pRow->szUserID);
    ListView_SetItemTextF(m_hList, nItem, 2, "%s", pRow->szCharName);
}

// 0x1001CD40: {WORD shard, (BYTE 1, UD_USER_CHAR_INFO)..., BYTE 0}. Rows that arrive after a
// "Clear" (m_bQueried 0) are read and dropped.
void CUserWindow::ReadUserData(CMassiveMsg* pMassive)
{
    EnableQuery();
    BYTE byMore = 0xFF;
    WORD wShardID = 0xFFFF;
    UserDataRead(*pMassive, wShardID);
    UserDataRead(*pMassive, byMore);
    while (byMore)
    {
        UD_USER_CHAR_INFO info;
        UserDataRead(*pMassive, info);
        info.szUserID[sizeof(info.szUserID) - 1] = '\0';
        info.szCharName[sizeof(info.szCharName) - 1] = '\0';
        if (m_bQueried)
        {
            UD_USER_ROW* pRow = new UD_USER_ROW;
            pRow->wShardID = wShardID;
            strcpy_s(pRow->szUserID, 128, info.szUserID);
            strcpy_s(pRow->szCharName, 64, info.szCharName);
            m_listUser.push_back(pRow);
            AddUserRow(pRow);
        }
        UserDataRead(*pMassive, byMore);
    }
    SMLog(SM_LOG_NOTIFY, "Shard[^8%s^0] Reported UserCharacterInfo!",
          GetShardName(wShardID).c_str());
}

// 0x1001CF20
void CUserWindow::EnableQuery()
{
    // "Query By NickName" (1052) too (the original enables it again only on "Clear").
    EnableItem(UW_QUERY_BY_CHARNAME, true);
    EnableItem(UW_QUERY_BY_USERID, true);
    EnableItem(UW_QUERY_BY_NICKNAME, true);
}

// 0x1001CF50
void CUserWindow::ClearUsers()
{
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    for (std::list<UD_USER_ROW*>::iterator it = m_listUser.begin(); it != m_listUser.end(); ++it)
        delete *it;
    m_listUser.clear();
    m_bQueried = 0;
}

// 0x1001CFF0
LRESULT CUserWindow::OnCopy(WPARAM wParam, LPARAM lParam)
{
    if (m_listUser.size() == 0)
    {
        SMLog(SM_LOG_WARNING, "there is no data to copy");
        return 0;
    }
    CopyUsersToClipboard();
    return 0;
}

// 0x1001D020
std::string CUserWindow::GetShardName(WORD wShardID)
{
    CERT_SHARD* pShard = g_pSMArch->FindShard(wShardID);
    if (pShard)
        return pShard->szName;
    char szName[256];
    sprintf_s(szName, 255, "Unknown(%d)", wShardID);
    return szName;
}

// 0x1001D130
void CUserWindow::CopyUsersToClipboard()
{
    std::string strText;
    strText += "ShardID\tUserID\tCharID\r\n";
    for (std::list<UD_USER_ROW*>::iterator it = m_listUser.begin(); it != m_listUser.end(); ++it)
    {
        UD_USER_ROW* pRow = *it;
        strText += GetShardName(pRow->wShardID);
        strText += "\t";
        strText += pRow->szUserID;
        strText += "\t";
        strText += pRow->szCharName;
        strText += "\r\n";
    }
    Clipboard_SetTextStripColorCodes(strText.c_str());
    SMLog(SM_LOG_NOTIFY, "user data copy to clipboard");
}

// 0x1001D330
int CALLBACK CUserWindow::CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
    UD_USER_SORT_PARAM* pSort = (UD_USER_SORT_PARAM*)lParamSort;
    std::string strText1 = ListView_GetItemTextString(pSort->hList, (int)lParam1,
                                                      pSort->nSubItem);
    std::string strText2 = ListView_GetItemTextString(pSort->hList, (int)lParam2,
                                                      pSort->nSubItem);
    return strcmp(strText1.c_str(), strText2.c_str());
}

// 0x1001D460: a column click sorts the list by that column; a right click on the list offers to
// copy the user ID or the character name of the selected row.
LRESULT CUserWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    if (wParam != UW_LIST)
        return 0;

    NMHDR* pHdr = (NMHDR*)lParam;
    if (pHdr->code == LVN_COLUMNCLICK)
    {
        UD_USER_SORT_PARAM sort;
        sort.hList = m_hList;
        sort.nSubItem = ((NMLISTVIEW*)lParam)->iSubItem;
        SendMessageA(m_hList, LVM_SORTITEMSEX, (WPARAM)&sort, (LPARAM)CompareItems);
        return 0;
    }
    if (pHdr->code != NM_RCLICK)
        return 0;

    CWin32Control_PopupMenu menu;
    const char* pszCharName = NULL;
    const char* pszUserID = NULL;
    char szText[1024] = { 0 };
    UD_USER_ROW* pRow = (UD_USER_ROW*)ListView_GetItemParam(
        m_hList, (int)ListView_GetFirstSelectedItem(m_hList));
    if (pRow)
    {
        pszUserID = pRow->szUserID;
        sprintf_s(szText, 0x400, "Copy to Clipboard [%s]", lstrlenA(pszUserID) ? pszUserID : "");
        menu.AppendItemF(0, 1, "%s", szText);
        pszCharName = pRow->szCharName;
        sprintf_s(szText, 0x400, "Copy to Clipboard [%s]",
                  lstrlenA(pszCharName) ? pszCharName : "");
        menu.AppendItemF(0, 2, "%s", szText);
    }
    int nCommand = menu.TrackAtCursor(m_hWnd);
    if (pszCharName || pszUserID)
    {
        // The commands are numbered from 1: closing the menu without a choice returns 0 and
        // copies nothing (the original numbers them from 0 and copies the user ID).
        const char* pszCopy = pszCharName;
        switch (nCommand)
        {
        case 1:
            pszCopy = pszUserID;
            // fall through
        case 2:
            if (pszCopy)
            {
                Clipboard_SetTextStripColorCodes(pszCopy);
                SMLog(SM_LOG_NOTIFY, "user data copy to clipboard");
            }
            break;
        }
    }
    return 0;
}

// 0x1001D650
LRESULT CUserWindow::OnClear(WPARAM wParam, LPARAM lParam)
{
    ClearUsers();
    EnableItem(UW_QUERY_BY_CHARNAME, true);
    EnableItem(UW_QUERY_BY_USERID, true);
    EnableItem(UW_QUERY_BY_NICKNAME, true);
    return 0;
}
