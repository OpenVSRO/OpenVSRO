#pragma once

#include <windows.h>
#include <list>

#include "ServerFramework/Win32Dialog.h"
#include "UserPropertyDlg.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

// Opcodes of the user page's conversation with the division manager.
enum
{
    SEC_OP_QUERY_USER_REQ   = 0x7400,   // string pattern of _QueryUser
    SEC_OP_ADD_USER_REQ     = 0x7401,   // SEC_SMC_USER
    SEC_OP_DELETE_USER_REQ  = 0x7402,   // DWORD serial
    SEC_OP_MODIFY_USER_REQ  = 0x7403,   // SEC_SMC_USER
    SEC_OP_QUERY_USER_ACK   = 0xB400,   // massive
    SEC_OP_ADD_USER_ACK     = 0xB401,   // BYTE result; 2: BYTE error
    SEC_OP_DELETE_USER_ACK  = 0xB402,
    SEC_OP_MODIFY_USER_ACK  = 0xB403,
};

typedef std::list<SEC_SMC_USER*> SecSMCUserList;

class __single_inheritance CUserSecurityGroupWindow;

// Handler of a division manager message: pMsg, or pMassive (pMsg NULL) for a massive message.
typedef void (CUserSecurityGroupWindow::*PFN_SEC_USER_HANDLER)(
    CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

// The page "User Security" (vftable 0x1007237C, 18 slots, 0x40088 bytes): the dialog 102 with
// the query of the console's accounts, the account list with its popup menu (add, delete,
// change the password, change the security groups) and the copy to the clipboard. It replaces
// only the destructor of CWin32Dialog.
class CUserSecurityGroupWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10004B90
    CUserSecurityGroupWindow();
    // 0x10004C60 (deleting 0x10004C40): frees the accounts.
    virtual ~CUserSecurityGroupWindow();

    // 0x10004CD0: the dialog (owner: pParent), its anchors, the list columns and handlers.
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x10004EC0: calls the handler of the opcode. False when it has none.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    // 0x10005480: frees the accounts and empties the list.
    LRESULT ClearUsers();

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x10004F00 WM_SIZE
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);         // 0x10005520 WM_NOTIFY (menu)
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);          // 0x10004F10 "Query"
    LRESULT OnCopy(WPARAM wParam, LPARAM lParam);           // 0x100057A0 "CopyToClipboard"

    // 0x10005020: massive {BYTE result; 2: BYTE error; then (BYTE 1, SEC_SMC_USER)..., BYTE 0}.
    void OnQueryUserAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    // 0x100052A0 / 0x10005340 / 0x100053E0: {BYTE result; 2: BYTE error}.
    void OnAddUserAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    void OnDeleteUserAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    void OnModifyUserAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

public:
    PFN_SEC_USER_HANDLER    m_aHandler[0xFFFF];     // +7C
    HWND                    m_hList;                // +40078
    SecSMCUserList          m_listUser;             // +4007C
};
