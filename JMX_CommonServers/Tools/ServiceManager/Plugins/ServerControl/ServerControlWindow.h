#pragma once

#include <windows.h>

#include "ServerFramework/WindowBase.h"
#include "ArchitectureView.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

class __single_inheritance CServerControlWindow;

// Handler of a division manager message: pMsg, or pMassive (pMsg NULL) for a massive message.
typedef void (CServerControlWindow::*PFN_SC_MSG_HANDLER)(CMsg* pMsg,
                                                         ServerFramework::CMassiveMsg* pMassive);
C_ASSERT(sizeof(PFN_SC_MSG_HANDLER) == 4);

// Opcodes of the plugin's conversation with the division manager (GlobalManager). The requests
// go to the division manager; the answers come back through the console (ISMPlugin::OnMsg).
enum
{
    SC_OP_FACULTY_REQ               = 0x7005,   // ping of a body
    SC_OP_LAUNCH_REQ                = 0x7006,
    SC_OP_SHUTDOWN_REQ              = 0x7007,
    SC_OP_SERVICE_REQ               = 0x7008,   // start / stop service
    SC_OP_MACHINE_STATUS_REQ        = 0x7009,
    SC_OP_CHANGE_SHARD_DATA_REQ     = 0x7010,
    SC_OP_SET_SHARD_SERVICE_REQ     = 0x7011,
    SC_OP_QUERY_SHARD_SERVICE_REQ   = 0x7012,
    SC_OP_REFRESH_ARTICLE_REQ       = 0x7202,
    SC_OP_REFRESH_FRANCHISE_IP_REQ  = 0x7205,
    SC_OP_SHUTDOWN_SAVE_REQ         = 0x7308,   // shutdown of a game server (saves the users)
    SC_OP_SUSPECTED_USER_REQ        = 0x4014,   // relayed to the shard manager (0x7203)

    SC_OP_SERVER_STATUS             = 0x2005,   // a body changed state (the console handles it
                                                // first)
    SC_OP_FACULTY_ACK               = 0xB005,
    SC_OP_LAUNCH_ACK                = 0xB006,
    SC_OP_SHUTDOWN_ACK              = 0xB007,
    SC_OP_SERVICE_ACK               = 0xB008,
    SC_OP_MACHINE_STATUS_ACK        = 0xB009,
    SC_OP_CHANGE_SHARD_DATA_ACK     = 0xB010,
    SC_OP_SET_SHARD_SERVICE_ACK     = 0xB011,
    SC_OP_QUERY_SHARD_SERVICE_ACK   = 0xB012,
    SC_OP_REFRESH_ARTICLE_ACK       = 0xB202,
    SC_OP_REFRESH_FRANCHISE_IP_ACK  = 0xB205,
    SC_OP_SHUTDOWN_SAVE_ACK         = 0xB308,
    SC_OP_SUSPECTED_USER_ACK        = 0x8014,
};

// Result byte of the answers.
enum
{
    SC_RESULT_OK    = 1,
    SC_RESULT_FAIL  = 2,
};

// The plugin's tab page (vftable 0x10051D8C, 0x40248 bytes): the architecture view filling it
// and the table of the handlers of the division manager's messages by opcode.
class CServerControlWindow : public ServerFramework::CWindowBase
{
public:
    // 0x10011060
    CServerControlWindow();
    // 0x100110E0
    virtual ~CServerControlWindow();

    // 0x10011140: the window "ServerControlWindow" (child of hParent), the architecture view, the
    // handlers and the 5 s timer of the pings; asks the division manager for the shard service
    // types (0x7012).
    bool Create(HINSTANCE hInstance, HWND hParent);
    // 0x10011330: calls the handler of the opcode. False when it has none.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnEraseBkgnd(WPARAM wParam, LPARAM lParam);    // 0x10011320 WM_ERASEBKGND
    LRESULT OnSize(WPARAM wParam, LPARAM lParam);          // 0x100112D0 WM_SIZE
    LRESULT OnCommand(WPARAM wParam, LPARAM lParam);       // control center buttons
    // 0x10011410 WM_TIMER (0x101, 5 s): pings every running body (0x7005) and asks the
    // machine managers for their machine's figures (0x7009).
    LRESULT OnTimer(WPARAM wParam, LPARAM lParam);

    // Handlers of the division manager's messages.
    void OnFacultyAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);          // 0x10011380
    void OnServerStatus(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);        // 0x10011640
    void OnLaunchAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);           // 0x10011660
    void OnShutdownAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);         // 0x100117C0
    void OnShutdownSaveAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);     // 0x10011920
    void OnServiceAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);          // 0x10011A80
    void OnMachineStatusAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);    // 0x10011BF0
    void OnRefreshArticleAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 0x10011E30
    void OnRefreshFranchiseIPAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);// 0x10011EE0
    void OnChangeShardDataAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);  // 0x10011F60
    void OnQueryShardServiceAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);// 0x10012170
    void OnSetShardServiceAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);  // 0x100123F0
    void OnSuspectedUserAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);    // 0x100124D0

public:
    CArchitectureView       m_ArchView;                 // +70
    PFN_SC_MSG_HANDLER      m_aHandler[0xFFFF];         // +24C
};

C_ASSERT(FIELD_OFFSET(CServerControlWindow, m_ArchView) == 0x70);
C_ASSERT(FIELD_OFFSET(CServerControlWindow, m_aHandler) == 0x24C);
C_ASSERT(sizeof(CServerControlWindow) == 0x40248);
