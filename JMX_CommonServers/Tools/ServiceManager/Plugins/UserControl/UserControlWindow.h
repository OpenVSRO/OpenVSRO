#pragma once

#include <windows.h>
#include <list>

#include "ServerFramework/Win32Control.h"
#include "ServerFramework/Win32Dialog.h"
#include "Tools/ServiceManager/Framework/TabWindow.h"
#include "UserListWindow.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

// Opcodes of the plugin's conversation with the division manager (GlobalManager). The requests
// go to the division manager; the answers come back through the console (ISMPlugin::OnMsg).
enum
{
    UC_OP_QUERY_USER_REQ    = 0x7200,   // string user ID (the GlobalManager's wildcards, "*" all)
    UC_OP_BAN_USER_REQ      = 0x7201,   // string user ID

    UC_OP_QUERY_USER_ACK    = 0xB200,   // massive
    UC_OP_BAN_USER_ACK      = 0xB201,
    // Taken by the main window and dropped; no division manager of the port sends it.
    UC_OP_IGNORED           = 0xB41D,
};

// Result byte of the answers.
enum
{
    UC_RESULT_OK    = 1,
    UC_RESULT_FAIL  = 2,
};

// Error byte of a failed ban.
enum
{
    UC_BAN_ERROR_NO_USER        = 1,
    UC_BAN_ERROR_RELAY_FAILED   = 2,
};

// Control IDs of the page's child windows (made by the page, not by the dialog template).
enum
{
    IDC_UC_USER_ID  = 256,
    IDC_UC_QUERY    = 257,
    IDC_UC_BAN      = 258,
};

// Longest user ID the page sends.
enum
{
    UC_USER_ID_MAX  = 128,
};

typedef std::list<UC_CONTENT_USER*> UCContentUserList;

class __single_inheritance CUserControlWindow;

// The page "UserControl" (vftable 0x1006FE9C, 18 slots, 0x402D8 bytes): the empty dialog 102
// with an edit box for the user ID, the buttons "Query" and "Ban!!" and the list of the users of
// the last query. It replaces only the destructor of CWin32Dialog.
class CUserControlWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10001740
    CUserControlWindow();
    // 0x10001B50 (deleting 0x10001800)
    virtual ~CUserControlWindow();

    // 0x10001C20: the dialog (owner: pParent, the tab window), its controls and handlers.
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x10001D50: frees the users of the last query.
    void ClearUsers();

    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);          // 0x10001F30 "Query"
    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x10002020 WM_SIZE
    LRESULT OnBan(WPARAM wParam, LPARAM lParam);            // 0x10002070 "Ban!!"
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);         // 0x100021B0 WM_NOTIFY

    // The answers, through the main window's handlers.
    void OnQueryUserAck(ServerFramework::CMassiveMsg* pMassive);    // 0x100022B0
    void OnBanUserAck(CMsg* pMsg);                                  // 0x10002550

public:
    ServerFramework::CWin32Control_Button   m_btnQuery;     // +7C
    ServerFramework::CWin32Control_Button   m_btnBan;       // +EC
    ServerFramework::CWin32Control_EditBox  m_editUserID;   // +15C
    CUserListWindow                         m_UserList;     // +1CC
    UCContentUserList                       m_listUser;     // +240
    // Never filled nor read: a table of message handlers like the main window's and a second tab
    // window (constructed and destroyed, never created).
    void*                                   m_apUnused[0xFFFF];     // +24C
    CTabWindow                              m_TabWindow;    // +40248
};
