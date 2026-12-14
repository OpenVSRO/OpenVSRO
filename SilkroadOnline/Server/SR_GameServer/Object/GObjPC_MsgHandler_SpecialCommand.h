#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>
#include <vector>
#include "SR_GameServer/ED_Job.h"

class CGObjPC;

class CMsg;


class CGameWorldMgr;

// GObjPC_GMCommand.cpp (part 43; the original source is GObjPC_MsgHandler_SpecialCommand.cpp):
// the GM commands a player sends (0x7010, answer 0xB010 {1, command, ...} / {2, error} or
// {2, command}). Slot 397 decides whether the player may use the command (0x1403 otherwise).
// Commands about a player who is not on this game server go to the shard manager as 0x7808
// {0x7010, JID, command, arguments}. The log text of the command goes to CGObjPC::LogGMCommand.

// ---------------------------------------------------------------------------------------------
// Provided by GS81 (the event daemon manager 0xD6A9AC) and GS77 (the game world manager)

struct ED_Job;

// CEventDaemonMgr::CheckEventJobValidity_wrap / sub_6120D0: CEventDaemonMgr::
// CheckEventJobValidityWrap / UnregisterJob (GEventDaemon.h).
// sub_5F7520 (player in edi, key in esi, manager in ebx): the player enters the instance of
// the key; 1 on success.
// CGameWorldMgr::Sub5F7520: GameWorldMgr.h.
// sub_5F9A20 (name in ecx; world / layer, JID pushed; the manager is asserted by the caller):
// 1 on success.
// CGameWorldMgr::RunTriggerByCodeName (sub_5F9A20): EventArg.h.

class CMsg;

// ED_Job (vftable 0xAF71A8, 0x40 bytes).
struct ED_Job
{
public:
    // sub_5235D0
    ED_Job();
    // ED_Job::dtor (0x521B10; sub_520330 is the deleting form)
    ~ED_Job();

    // ED_Job::vf00 (0x521BB0): the version, the job and its actions.
    virtual BOOL Write(CMsg* pMsg, DWORD dwVersion);                        // 0
    // ED_Job::vf01 (0x521D60): FALSE (the rest of the message skipped) unless the version is
    // 100 and every action reads.
    virtual BOOL Read(CMsg* pMsg);                                          // 1

    // sub_523530 (job in eax): the name is emptied and the actions are freed.
    void Clear();

public:
    std::string                 m_strName;  // +04
    BYTE                        m_by20;     // +20
    DWORD                       m_dw24;     // +24
    DWORD                       m_dw28;     // +28
    DWORD                       m_dw2C;     // +2C
    std::vector<ED_Action*>     m_vecAction; // +30
};

C_ASSERT(FIELD_OFFSET(ED_Job, m_strName) == (sizeof(void*) == 8 ? 8 : 0x04));

C_ASSERT(FIELD_OFFSET(ED_Job, m_by20) == (sizeof(void*) == 8 ? 40 : 0x20));

C_ASSERT(FIELD_OFFSET(ED_Job, m_dw2C) == (sizeof(void*) == 8 ? 52 : 0x2C));

C_ASSERT(FIELD_OFFSET(ED_Job, m_vecAction) == (sizeof(void*) == 8 ? 56 : 0x30));

C_ASSERT(sizeof(ED_Job) == (sizeof(void*) == 8 ? 80 : 0x40));
