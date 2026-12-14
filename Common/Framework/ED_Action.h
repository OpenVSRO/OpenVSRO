#pragma once

#include <windows.h>

class CMsg;

// The event daemon (a GM's scripted event job, ED_Job) is shared by the game server and the client:
// both stream a job as the version 100, the job fields, then each action preceded by its type BYTE.
// The action classes differ per program (the server's EDA_SpawnGObj is 0x288 bytes, the client's
// 0x27C; the client's strings are pooled), so each program derives its own actions from this common
// root (RTTI .?AUED_Action@@; client vftable 0x00D81E5C with two __purecall slots, constructor
// 0x4EE100 = the vftable store only).

// The type BYTE of an action (ED_Action::m_nType).
enum
{
    ED_ACTION_SPAWN_GOBJ    = 0,
    ED_ACTION_SHOW_MSG      = 1,
};

// The common part of the actions. No virtual destructor in either binary: each program frees its
// actions through its EDA_Delete, which destroys a show-message action through its own type.
struct ED_Action
{
public:
    // slot 0: the action into the message; FALSE on failure.
    virtual BOOL Write(CMsg* pMsg) = 0;                                     // 0
    // slot 1: the action from the message; FALSE on failure.
    virtual BOOL Read(CMsg* pMsg) = 0;                                      // 1

public:
    int     m_nType;        // +04 ED_ACTION_*, set by ED_Job::Read
};

C_ASSERT(FIELD_OFFSET(ED_Action, m_nType) == (sizeof(void*) == 8 ? 8 : 4));
