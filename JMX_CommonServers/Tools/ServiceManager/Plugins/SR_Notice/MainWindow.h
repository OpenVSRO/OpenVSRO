#pragma once

#include <windows.h>

#include "ServerFramework/Win32Dialog.h"

class CMsg;
struct CERT_SHARD;

namespace ServerFramework
{
class CMassiveMsg;
}

class __single_inheritance CMainWindow;

// Handler of a division manager message: pMsg, or pMassive (pMsg NULL) for a massive message.
typedef void (CMainWindow::*PFN_SR_NOTICE_MSG_HANDLER)(CMsg* pMsg,
                                                       ServerFramework::CMassiveMsg* pMassive);

// Opcodes of the plugin. The notice goes to the shard manager of a shard as the relay request
// of the division manager (0x7203 {WORD manager body, WORD 0x4004, payload}); the shard
// manager's answer comes back unwrapped from 0xB203 through the console (ISMPlugin::OnMsg).
enum
{
    SR_NOTICE_OP_RELAY_REQ      = 0x7203,
    SR_NOTICE_OP_NOTICE_REQ     = 0x4004,   // string notice (the division manager adds the
                                            // operator's ID and name)
    SR_NOTICE_OP_NOTICE_ACK     = 0x8004,   // BYTE result, WORD shard, string notice if 1
};

// Result byte of the answer.
enum
{
    SR_NOTICE_RESULT_OK = 1,
};

enum
{
    // Item data of the "All" item of the shard combo box (the others carry their CERT_SHARD).
    SR_NOTICE_ALL_SHARDS    = 1,
    // Longest notice the window sends.
    SR_NOTICE_TEXT_MAX      = 200,
};

// The plugin's tab page (vftable 0x10039A1C, 18 slots, 0x4007C bytes): the dialog 101 with the
// shard combo box, the notice edit and "Send", and the table of the handlers of the division
// manager's messages by opcode. It replaces only the destructor of CWin32Dialog.
class CMainWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10001000
    CMainWindow();
    // 0x100010A0 (deleting 0x10001080)
    virtual ~CMainWindow();

    // 0x100010F0: the dialog (child of hParent) and its handlers; fills the combo box with the
    // shards of the division and "All".
    bool Create(HINSTANCE hInstance, HWND hParent);
    // 0x100011E0: calls the handler of the opcode. False when it has none.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x10001220 WM_SIZE
    LRESULT OnSend(WPARAM wParam, LPARAM lParam);           // 0x10001230 "Send"

    // 0x10001570: the shard manager's answer to a notice.
    void OnNoticeAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

private:
    // The notice to the shard manager of the shard (inlined twice in OnSend).
    void SendNotice(CERT_SHARD* pShard, const char* pszNotice);

public:
    PFN_SR_NOTICE_MSG_HANDLER   m_aHandler[0xFFFF];     // +7C
    HWND                        m_hShard;               // +40078 combo box of the shards
};
