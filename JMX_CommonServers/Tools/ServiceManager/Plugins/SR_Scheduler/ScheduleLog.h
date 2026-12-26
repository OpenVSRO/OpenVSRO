#pragma once

#include <windows.h>
#include <sqltypes.h>
#include <string>

#include "ServerFramework/Win32Dialog.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

class __single_inheritance CScheduleLog;

// Handler of a message of the division manager: pMsg, or pMassive (pMsg NULL) for a massive
// message.
typedef void (CScheduleLog::*PFN_SH_LOG_MSG_HANDLER)(CMsg* pMsg,
                                                     ServerFramework::CMassiveMsg* pMassive);

// A row of _LogSchedule as the page reads it from 0x8020 (0x70 bytes; ctor 0x10007790, dtor
// 0x10007800).
struct SH_SCHEDULE_LOG_ROW
{
    DWORD               dwLogIdx;           // +00
    std::string         strServerType;      // +04
    DWORD               dwServerBodyID;     // +20
    std::string         strDefineName;      // +24
    DWORD               dwScheduleIdx;      // +40
    std::string         strOccurrenceType;  // +44
    TIMESTAMP_STRUCT    tsOccurrence;       // +60
};

// The page "Schedule Log" (vftable 0x1007E70C, 18 slots, 0x40080 bytes): the dialog 102 with the
// shard combo box, the time range, "Query", "Copy To Clipboard" and the list of the
// _LogSchedule rows of the shard (0x7203 with 0x4020 to the shard's SR_ShardManager, massive
// answer 0x8020). It replaces only the destructor of CWin32Dialog.
class CScheduleLog : public ServerFramework::CWin32Dialog
{
public:
    // 0x100069B0
    CScheduleLog();
    // 0x10006A40 (deleting 0x10006A20)
    virtual ~CScheduleLog();

    // 0x10006A90: the dialog 102 (child of the tab window) and Init.
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x10006B10: the controls, the list's columns, the handlers and the shards. True.
    bool Init();
    // 0x10006AD0: calls the handler of the opcode. False when it has none.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

    // 0x10006FB0: the shards of the architecture (item data: shard ID); none selected.
    void FillShardCombo();
    // 0x10006D40: the body that manages the selected shard (CERT_SHARD::wManagerID), 0 if none.
    WORD GetShardManagerID();

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);               // 0x10006D80 WM_SIZE
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);             // 0x10006D90 WM_NOTIFY
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);              // 0x10007020 "Query"
    LRESULT OnCopyToClipboard(WPARAM wParam, LPARAM lParam);    // 0x10007420 "Copy To Clipboard"

    // 0x10007450: 0x8020, the log rows.
    void OnScheduleLogAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

public:
    PFN_SH_LOG_MSG_HANDLER  m_aHandler[0xFFFF];     // +7C
    HWND                    m_hList;                // +40078 1054
    HWND                    m_hShard;               // +4007C 1047
};
