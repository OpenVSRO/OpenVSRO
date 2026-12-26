#pragma once

#include <list>
#include <string>

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// A user found by the page "USER" (0xC2 bytes, allocated per row of the answer 0x8008).
struct UD_USER_ROW
{
    WORD    wShardID;           // +0
    char    szUserID[128];      // +2
    char    szCharName[64];     // +82
};

// Row of the answer 0x8008 (192 bytes, read whole).
struct UD_USER_CHAR_INFO
{
    char    szUserID[128];      // +0
    char    szCharName[64];     // +80
};

// Sort parameter of LVM_SORTITEMSEX (the list and the clicked column).
struct UD_USER_SORT_PARAM
{
    HWND    hList;
    int     nSubItem;
};

// Page "USER" (dialog 101, 0x94 bytes): the users and characters of a user ID, character name or
// nickname on every shard (request 0x4008 over the relay 0x7203 to each shard manager, answers
// 0x8008). vftable 0x100A7244, 18 slots, of which only the destructor is replaced.
class CUserWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x1001C370
    CUserWindow();
    // 0x1001C400 (scalar deleting destructor 0x1001C3E0): the rows are not freed.
    virtual ~CUserWindow();

    // 0x1001C470: the dialog (child of pParent), the list and the handlers.
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x1001C590 (CMainWindow::Destroy): ClearUsers.
    void Clear();
    // 0x1001CF20: enables "Query By CharName" and "Query By UserID" (not "Query By NickName").
    void EnableQuery();
    // 0x1001CD40: the answer 0x8008 of a shard after its two result bytes.
    void ReadUserData(ServerFramework::CMassiveMsg* pMassive);

    // 0x1001C5B0: request 0x4008 {BYTE type, string} to the manager of every shard; empties the
    // list view (not the rows).
    void QueryAll(BYTE byType, const std::string& strQuery);
    // 0x1001CCB0: the list item of the row.
    void AddUserRow(UD_USER_ROW* pRow);
    // 0x1001CF50: empties the list view, frees the rows and ends the query.
    void ClearUsers();
    // 0x1001D130: header and every row (shard, user ID, character) to the clipboard.
    void CopyUsersToClipboard();
    // 0x1001D020: the shard name, "Unknown(<id>)" for an unknown shard.
    static std::string GetShardName(WORD wShardID);
    // 0x1001D330: LVM_SORTITEMSEX comparison of the texts of the clicked column.
    static int CALLBACK CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x1001C5A0 WM_SIZE
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);         // 0x1001D460 WM_NOTIFY
    LRESULT OnQueryByCharName(WPARAM wParam, LPARAM lParam);    // 0x1001C9B0 (1049)
    LRESULT OnQueryByUserID(WPARAM wParam, LPARAM lParam);      // 0x1001CB30 (1051)
    LRESULT OnQueryByNickName(WPARAM wParam, LPARAM lParam);    // 0x1001C850 (1052)
    LRESULT OnCopy(WPARAM wParam, LPARAM lParam);           // 0x1001CFF0 "CopyToClipboard" (1053)
    LRESULT OnClear(WPARAM wParam, LPARAM lParam);          // 0x1001D650 "Clear" (1054)

public:
    HWND                        m_hList;        // +7C  result list (1050)
    DWORD                       m_nShardCount;  // +80  shards at Create (not read)
    BYTE                        m_by84;         // +84  not used
    BYTE                        m_bQueried;     // +85  a query was sent since the last clear
    std::list<UD_USER_ROW*>     m_listUser;     // +88  rows of the answers
};
