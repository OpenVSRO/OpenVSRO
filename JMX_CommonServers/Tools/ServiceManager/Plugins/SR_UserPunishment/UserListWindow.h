#pragma once

#include <windows.h>
#include <sqltypes.h>
#include <list>

#include "ServerFramework/Win32Dialog.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

// Opcodes of the user list's conversation with the division manager.
enum
{
    UP_OP_QUERY_ACCOUNT_REQ     = 0x7405,   // BYTE query; 1: string user ID
    UP_OP_QUERY_ACCOUNT_ACK     = 0xB406,   // massive
};

// What 0x7405 asks for (the procedure _ViewContentUser of the account DB).
enum
{
    UP_ACCOUNT_QUERY_BY_ID      = 1,
    UP_ACCOUNT_QUERY_BLOCKED    = 2,
    UP_ACCOUNT_QUERY_EXPIRED    = 3,
};

// Longest user ID the pages send.
enum
{
    UP_USER_ID_MAX  = 128,
};

#pragma pack(push, 1)
// A row of _ViewContentUser as 0xB406 sends it (0xA5 bytes, operator new; the item data of its
// list row).
struct UP_CONTENT_ACCOUNT
{
    DWORD               dwJID;          // +0
    char                szUserID[128];  // +4
    BYTE                byBlockType;    // +84  0: not blocked, else the punishment type
    TIMESTAMP_STRUCT    timeBegin;      // +85
    TIMESTAMP_STRUCT    timeEnd;        // +95
};
#pragma pack(pop)

typedef std::list<UP_CONTENT_ACCOUNT*> UPContentAccountList;

class __single_inheritance CUserListWindow;

// Handler of a division manager message: pMsg, or pMassive (pMsg NULL) for a massive message.
typedef void (CUserListWindow::*PFN_UP_USERLIST_HANDLER)(CMsg* pMsg,
                                                         ServerFramework::CMassiveMsg* pMassive);

// The page "UserList" (vftable 0x10078354, 18 slots, 0x4008C bytes): the dialog 101 with the
// user ID, the queries by ID, of the blocked and of the expired accounts, the account list and
// the copy to the clipboard. It replaces only the destructor of CWin32Dialog.
class CUserListWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10009E60
    CUserListWindow();
    // 0x10009F10 (deleting 0x10009EF0)
    virtual ~CUserListWindow();

    // 0x10009F80: the dialog (owner: hParent), its handlers and the list columns.
    bool Create(HINSTANCE hInstance, HWND hParent);
    // 0x1000A1B0: calls the handler of the opcode. False when it has none.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    // 0x1000A110 (0x1000A100 jumps here): frees the accounts and empties the list.
    LRESULT ClearAccounts();
    // 0x1000A910: the accounts as text to the clipboard: 0 all of them (with a header line),
    // 1 the selected ones (with the header), 2 the user IDs of the selected ones.
    LRESULT CopyToClipboard(int nMode);
    // 0x1000AFD0: LVM_SORTITEMSEX comparison of two rows by the clicked column.
    static int CALLBACK CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);

    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);          // 0x1000A200 "Query"
    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x1000A3B0 WM_SIZE
    LRESULT OnQueryBlocked(WPARAM wParam, LPARAM lParam);   // 0x1000A7E0 "Query Blocked User"
    LRESULT OnQueryExpired(WPARAM wParam, LPARAM lParam);   // 0x1000A870 "Query Block Expired User"
    LRESULT OnCopy(WPARAM wParam, LPARAM lParam);           // 0x1000A900 "CopyToClipboard"
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);         // 0x1000B220 WM_NOTIFY

    // 0x1000A3C0: massive {BYTE result; 1: (BYTE 1, the row)..., BYTE 0}.
    void OnQueryAccountAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

private:
    // Inlined in the three queries: the query buttons off, 0x7405 {BYTE query}.
    void SendQuery(BYTE byQuery);

public:
    PFN_UP_USERLIST_HANDLER m_aHandler[0xFFFF];     // +7C
    UPContentAccountList    m_listAccount;          // +40078
    HWND                    m_hList;                // +40084
    BYTE                    m_byQuery;              // +40088 the last query
};
