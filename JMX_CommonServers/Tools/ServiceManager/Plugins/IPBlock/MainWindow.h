#pragma once

#include <windows.h>
#include <string>

#include "ServerFramework/Win32Dialog.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

class __single_inheritance CMainWindow;

// Handler of a division manager message: pMsg, or pMassive (pMsg NULL) for a massive message.
typedef void (CMainWindow::*PFN_IPBLOCK_MSG_HANDLER)(CMsg* pMsg,
                                                     ServerFramework::CMassiveMsg* pMassive);

// Columns of the IP list.
enum
{
    IPBLOCK_COLUMN_IDX          = 0,
    IPBLOCK_COLUMN_IP_BEGIN     = 1,
    IPBLOCK_COLUMN_IP_END       = 2,
    IPBLOCK_COLUMN_GM           = 3,
    IPBLOCK_COLUMN_ISSUE_DATE   = 4,
    IPBLOCK_COLUMN_ISP_NAME     = 5,
    IPBLOCK_COLUMN_DESCRIPTION  = 6,
    IPBLOCK_COLUMN_COUNT        = 7,
};

// The plugin's tab page (vftable 0x1003ABBC, 18 slots, 0x400A4 bytes): the dialog 101 with the
// IP type combo box, the IP address, "Query", "Clear", "Copy To Clipboard" and the IP list, and
// the table of the handlers of the division manager's messages by opcode (always empty). It
// replaces only the destructor of CWin32Dialog.
class CMainWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x100022D0
    CMainWindow();
    // 0x10002380 (deleting 0x10002360)
    virtual ~CMainWindow();

    // 0x10002410: the dialog (child of hParent), the list's columns and the handlers.
    bool Create(HINSTANCE hInstance, HWND hParent);
    // 0x100025F0: calls the handler of the opcode. False when it has none.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    // 0x100025D0 (reached only from CLoginIP::Destroy): LVM_DELETEALLITEMS.
    void Destroy();

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);               // 0x10002630 WM_SIZE
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);             // 0x10002640 WM_NOTIFY
    LRESULT OnCopyToClipboard(WPARAM wParam, LPARAM lParam);    // 0x10002C40 "Copy To Clipboard"
    LRESULT OnClear(WPARAM wParam, LPARAM lParam);              // 0x10002CA0 "Clear"
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);              // 0x10002CF0 "Query"

    // 0x10002870: right click on the list; only fetches the control (no menu).
    void OnListRClick(int nCtrlID);
    // 0x10002880 (not referenced): "New IP Block" dialog and its range checks; adds nothing.
    void InsertIP();
    // 0x10002B90 (not referenced): the "Idx" column of the row as a number (without a caller
    // the original's code drops the value).
    DWORD GetItemIdx(int nItem);

public:
    PFN_IPBLOCK_MSG_HANDLER m_aHandler[0xFFFF];     // +7C
    std::string             m_strUserID;            // +40078 the console's login
    int                     m_nColumns;             // +40094 columns copied to the clipboard
    HWND                    m_hIPType;              // +40098 combo box of the IP types (empty)
    HWND                    m_hIP;                  // +4009C IP address
    HWND                    m_hList;                // +400A0 IP list
};
