#pragma once

#include <windows.h>

#include "ServerFramework/CertData.h"
#include "ServerFramework/Win32Dialog.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

// Opcodes of the description page's conversation with the division manager. Every request is
// answered {BYTE 1} or {BYTE 2, BYTE error} with the same opcode | 0x8000, and on success the
// division manager sends the refreshed security data (0x3306) as well.
enum
{
    SEC_OP_ADD_DESC_REQ             = 0x7300,   // string name, string description
    SEC_OP_DELETE_DESC_REQ          = 0x7301,   // DWORD description ID
    SEC_OP_ADD_ASSIGN_REQ           = 0x7304,   // BYTE group ID, DWORD description ID
    SEC_OP_DELETE_ASSIGN_REQ        = 0x7305,   // BYTE group ID, DWORD description ID
    SEC_OP_MODIFY_DESC_REQ          = 0x7307,   // DWORD description ID, string description
    SEC_OP_ADD_DESC_ACK             = 0xB300,
    SEC_OP_DELETE_DESC_ACK          = 0xB301,
    SEC_OP_ADD_GROUP_ACK            = 0xB302,   // never asked for: adding a group is blocked
    SEC_OP_DELETE_GROUP_ACK         = 0xB303,   // never asked for: deleting a group is blocked
    SEC_OP_ADD_ASSIGN_ACK           = 0xB304,
    SEC_OP_DELETE_ASSIGN_ACK        = 0xB305,
    SEC_OP_MODIFY_DESC_ACK          = 0xB307,
    SEC_OP_SECURITY_DATA            = 0x3306,   // massive; the console's architecture reads it
};

class __single_inheritance CSecurityDescriptionWindow;

// Handler of a division manager message: pMsg, or pMassive (pMsg NULL) for a massive message.
typedef void (CSecurityDescriptionWindow::*PFN_SEC_DESC_HANDLER)(
    CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

// The page "Security Description" (vftable 0x10071E9C, 18 slots, 0x4008C bytes): the dialog 101
// with the security groups, the descriptions assigned to the selected group and all the
// security descriptions, each list with its popup menu. It replaces only the destructor of
// CWin32Dialog.
class CSecurityDescriptionWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10001490
    CSecurityDescriptionWindow();
    // 0x10001560 (deleting 0x10001540)
    virtual ~CSecurityDescriptionWindow();

    // 0x100015B0: the dialog (owner: pParent), its anchors, the list columns and handlers, and
    // the descriptions and groups of the console's architecture.
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x10001AA0: calls the handler of the opcode. False when it has none.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

    // 0x100017B0: every security description into the description list.
    void FillDescriptionList();
    // 0x10001820: every security group into the group list.
    void FillGroupList();
    // 0x10001890: the descriptions assigned to the group into the assignment list.
    void FillAssignList(const CERT_DATA_GROUP* pGroup);
    // 0x10001990 / 0x10001A00 / 0x10001A70: a row of the description, group or assignment list
    // (the item data is the record).
    void AddDescriptionRow(CERT_DATA_SETTING* pDesc);
    void AddGroupRow(CERT_DATA_GROUP* pGroup);
    void AddAssignRow(CERT_DATA_GROUP_IP* pAssign, const CERT_DATA_SETTING* pDesc);

    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);         // 0x10001C00 WM_NOTIFY
    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x10002440 WM_SIZE

    // 0x10001C80: the popup menu of the description list (add, delete, edit, assign).
    LRESULT OnDescriptionMenu();
    // 0x100021A0: the popup menu of the group list (both commands are blocked).
    LRESULT OnGroupMenu();
    // 0x10002270: the popup menu of the assignment list (delete).
    LRESULT OnAssignMenu();
    // 0x100023F0: a group was selected (LVN_ITEMCHANGED): its descriptions.
    LRESULT OnGroupChanged();

    // 0x10001AE0: the answer of a job, {BYTE result; 2: BYTE error}.
    void OnJobAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    // 0x10002450: the console has the refreshed security data (0x3306).
    void OnSecurityData(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

public:
    PFN_SEC_DESC_HANDLER    m_aHandler[0xFFFF];     // +7C
    HWND                    m_hDescList;            // +40078
    HWND                    m_hGroupList;           // +4007C
    HWND                    m_hAssignList;          // +40080
    BOOL                    m_bJobPending;          // +40084 a job was sent and not answered
    int                     m_nGroupSelection;      // +40088 the group selected for the job
};
