#pragma once

#include <windows.h>
#include <map>

#include "ServerFramework/Win32Dialog.h"
#include "ScheduleData.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

class __single_inheritance CScheduleControler;

// Handler of a message of the division manager: pMsg, or pMassive (pMsg NULL) for a massive
// message.
typedef void (CScheduleControler::*PFN_SH_CONTROLER_MSG_HANDLER)(
    CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

// The schedules read for the selected define, by schedule index (filled, cleared and freed;
// nothing reads them).
typedef std::map<DWORD, SH_SCHEDULE_ROW> ShScheduleRowMap;

// The page "Schedule Controler" (vftable 0x1007E53C, 18 slots, 0x400F0 bytes): the dialog 101
// with the shard combo box, the defines of the shard (_RefScheduleDefine), the schedules of the
// selected define (_Schedule) and the fields of a new schedule ("Add", "Delete"). It asks the
// shard's SR_ShardManager through the division manager (0x7203 with 0x4019, 0x401A, 0x401B) and
// handles the massive answers 0x8019, 0x801A and 0x801B. It replaces only the destructor of
// CWin32Dialog.
//
// "All Delete", "Set All Shard Like Current Shard", "Execute" and the "Time Change" pickers
// have no handler.
class CScheduleControler : public ServerFramework::CWin32Dialog
{
public:
    // 0x100021E0
    CScheduleControler();
    // 0x100022D0 (deleting 0x10002260)
    virtual ~CScheduleControler();

    // 0x10002340: the dialog 101 (child of the tab window) and Init.
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x100023D0: the controls, the lists' columns, the handlers and the combo boxes. True.
    bool Init();
    // 0x10002390: calls the handler of the opcode. False when it has none.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

    // 0x10002810: the shards of the architecture (item data: shard ID).
    void FillShardCombo();
    // 0x10002880: the schedule types (item data: type; the first selected), the fields of type
    // 1 and the weekdays.
    void FillTypeCombo();
    // 0x10002950: hours 00..24, minutes and seconds 00..60 of the duration (first selected).
    void FillDurationCombos();
    // 0x10002A40: enables the fields of a type; the begin date is always enabled. The "Type
    // Data" box is emptied when enabled, else set to "1".
    void EnableRuleFields(bool bEndDate, bool bMonth, bool bWeek, bool bDay, bool bDayOfWeek,
                          bool bRepeatMin, bool bActiveMin, bool bTypeData);
    // 0x10002B10: the "Type Data" label and the fields of the type.
    void ShowTypeFields(WORD wType);
    // 0x10002CF0: empties month, week, day, weekday, repeat and active minutes, "Desc" and
    // "Param".
    void ClearRuleFields();

    // 0x10002D90: the index of the selected define (column 0), 0 without a known shard.
    DWORD GetSelectedDefineIdx();
    // 0x10002E90: the index of the selected schedule (column 0).
    DWORD GetSelectedScheduleIdx();
    // 0x10002F60: the body that manages the selected shard (CERT_SHARD::wManagerID), 0 if none.
    WORD GetShardManagerID();

    // 0x10002FA0: 0x401B SH_CHANGE_INSERT of the row for the selected define.
    void SendInsertSchedule(const SH_SCHEDULE_ROW* pRow);
    // 0x10003060 (reached only in the modify mode, which nothing turns on): 0x401B
    // SH_CHANGE_MODIFY of the row for the selected schedule.
    void SendModifySchedule(const SH_SCHEDULE_ROW* pRow);
    // 0x10003440: 0x401A for the selected define; the schedule list stays disabled until the
    // answer.
    void QuerySchedules();

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x10003150 WM_SIZE
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);         // 0x10003160 WM_NOTIFY
    LRESULT OnTypeChange(WPARAM wParam, LPARAM lParam);     // 0x10003390 type, CBN_SELCHANGE
    LRESULT OnShardChange(WPARAM wParam, LPARAM lParam);    // 0x100033C0 shard / "Refresh"
    LRESULT OnAdd(WPARAM wParam, LPARAM lParam);            // 0x100034E0 "Add"
    LRESULT OnDelete(WPARAM wParam, LPARAM lParam);         // 0x10003C60 "Delete"

    // 0x10003D80: 0x8019, the defines and the shard's time.
    void OnScheduleInitAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    // 0x10003F50: 0x801A, the schedules of the define.
    void OnScheduleDefineAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    // 0x100042F0: 0x801B, a change was made; asks the schedules again.
    void OnScheduleChangeAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

public:
    PFN_SH_CONTROLER_MSG_HANDLER    m_aHandler[0xFFFF];     // +7C
    HWND                m_hShard;               // +40078 1001
    HWND                m_hDefineList;          // +4007C 1009
    HWND                m_hScheduleList;        // +40080 1010
    HWND                m_hType;                // +40084 1006
    HWND                m_hAdd;                 // +40088 1008
    HWND                m_hSettingGroup;        // +4008C 1007
    HWND                m_h40090;               // +40090 never set
    HWND                m_hCurrentDate;         // +40094 1028
    HWND                m_hCurrentTime;         // +40098 1027
    HWND                m_h4009C;               // +4009C never set
    HWND                m_hRefresh;             // +400A0 1035
    HWND                m_hTypeData;            // +400A4 1019
    HWND                m_hBeginDate;           // +400A8 1014
    HWND                m_hEndDate;             // +400AC 1015
    HWND                m_hMonth;               // +400B0 1020
    HWND                m_hWeek;                // +400B4 1021
    HWND                m_hDay;                 // +400B8 1022
    HWND                m_hDayOfWeek;           // +400BC 1023
    HWND                m_hRepeatMin;           // +400C0 1024
    HWND                m_hActiveMin;           // +400C4 1025
    HWND                m_hStartTime;           // +400C8 1017
    HWND                m_hDurationDay;         // +400CC 1041
    HWND                m_hDurationHour;        // +400D0 1042
    HWND                m_hDurationMin;         // +400D4 1043
    HWND                m_hDurationSec;         // +400D8 1044
    // +400DC: "Add" sends a modification of the selected schedule instead of a new one. Never
    // set (the object is a zeroed global).
    bool                m_bModify;
    DWORD               m_dw400E0;              // +400E0 never used
    ShScheduleRowMap    m_mapSchedule;          // +400E4
};
