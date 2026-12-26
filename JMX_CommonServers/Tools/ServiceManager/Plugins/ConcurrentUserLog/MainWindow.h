#pragma once

#include <windows.h>
#include <sqltypes.h>
#include <map>
#include <string>

#include "ServerFramework/Win32Dialog.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

class __single_inheritance CMainWindow;

// Handler of a division manager message: pMsg, or pMassive (pMsg NULL) for a massive message.
typedef void (CMainWindow::*PFN_CUL_MSG_HANDLER)(CMsg* pMsg,
                                                 ServerFramework::CMassiveMsg* pMassive);

// Opcodes of the division manager the window uses.
enum
{
    // {WORD shard (0 all shards), BYTE period (CUL_PERIOD_*), string begin, string end}, both
    // times "Y-M-D hh:mm:ss".
    CUL_OP_QUERY_LOG        = 0x7412,
    // Massive: {WORD shard of the query, (BYTE 1, CUL_LOG_RECORD)..., BYTE 0}.
    CUL_OP_QUERY_LOG_ACK    = 0xB412,
};

// Item data of the period combo box (the second argument of _GetConcurrentUserLog).
enum
{
    CUL_PERIOD_HOUR     = 0,
    CUL_PERIOD_DAY      = 1,
    CUL_PERIOD_WEEK     = 2,
    CUL_PERIOD_MONTH    = 3,
};

#pragma pack(push, 1)

// One row of _GetConcurrentUserLog as the division manager sends it (38 bytes).
struct CUL_LOG_RECORD
{
    TIMESTAMP_STRUCT    tsBegin;        // +0
    TIMESTAMP_STRUCT    tsEnd;          // +10
    WORD                wShardID;       // +20
    DWORD               dwUserCount;    // +22
};

#pragma pack(pop)

// A row of the "All Shards" list (0x2C bytes): one period and the user count of every shard
// that has a record for it.
struct CUL_PERIOD_ROW
{
    TIMESTAMP_STRUCT        tsBegin;        // +0
    TIMESTAMP_STRUCT        tsEnd;          // +10
    std::map<WORD, DWORD>   mapUserCount;   // +20 shard ID -> users
};

// The periods of the "All Shards" list by the text of their begin time.
typedef std::map<std::string, CUL_PERIOD_ROW*> CulPeriodRowMap;

// The plugin's tab page (vftable 0x1006FAC4, 18 slots, 0x40098 bytes): the dialog 101 with the
// shard and period combo boxes, the begin and end date and time pickers, "Query", "Copy To
// Clipboard", "Reload Statistics Data" (no handler) and the log list, and the table of the
// handlers of the division manager's messages by opcode. It replaces only the destructor of
// CWin32Dialog.
class CMainWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x100011C0
    CMainWindow();
    // 0x10001250 (deleting 0x10001230)
    virtual ~CMainWindow();

    // 0x100012A0: the dialog (child of hParent), the combo boxes and the handlers.
    bool Create(HINSTANCE hInstance, HWND hParent);
    // 0x100014C0: calls the handler of the opcode. False when it has none.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);               // 0x10001500 WM_SIZE
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);              // 0x10001510 "Query"
    LRESULT OnCopyToClipboard(WPARAM wParam, LPARAM lParam);    // 0x100016B0 "Copy To Clipboard"

    // 0x100016D0: 0xB412, the log.
    void OnQueryLogAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

    // 0x10002470: enables or disables the controls 1000..1009 (all but the edit box).
    void EnableControls(bool bEnable);

public:
    PFN_CUL_MSG_HANDLER m_aHandler[0xFFFF];     // +7C
    HWND                m_hList;                // +40078 log list
    HWND                m_hShard;               // +4007C shard combo box (item data: shard ID)
    HWND                m_hPeriod;              // +40080 period combo box (CUL_PERIOD_*)
    HWND                m_hBeginDate;           // +40084
    HWND                m_hBeginTime;           // +40088
    HWND                m_hEndDate;             // +4008C
    HWND                m_hEndTime;             // +40090
    int                 m_nColumns;             // +40094 columns of the list
};
