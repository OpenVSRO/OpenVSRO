#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"              // LString, LVector
#include "Common/Framework/ED_Action.h"

class CMsg;

// ED_Job (RTTI .?AUED_Job@@; slots 0xD81EBC Write 0x4F2C00 / 0xD81EC0 Read 0x4F2E60): a GM's event
// daemon job, a named set of actions (EDA_SpawnGObj / EDA_ShowMsg) the event action script loader
// LoadEventActionScript (0x4F3310) builds and streams. 0x40 bytes. The client's own copy of the game
// server's job, with pooled strings and without the server's asserts. The destructor is not virtual.
struct ED_Job
{
public:
    // The stream version (Read accepts only this one).
    enum { VERSION = 100 };

    // 0x4F29F0: an empty job (m_dw24 / m_dw2C 0).
    ED_Job();
    // 0x4F2DC0: Clear, then the members.
    ~ED_Job();

    // 0x4F2C00 (slot 0): dwVersion, the job fields, the action count BYTE, then each action's type
    // BYTE and the action; FALSE as soon as an action fails.
    virtual BOOL Write(CMsg* pMsg, DWORD dwVersion);                        // 0
    // 0x4F2E60 (slot 1): FALSE (the rest of the message skipped) unless the version is VERSION and
    // every action reads; an unknown action type gives FALSE as it is.
    virtual BOOL Read(CMsg* pMsg);                                          // 1

    // 0x4F24E0 (also from LoadEventActionScript): the name emptied and the actions freed.
    void Clear();

public:
    LString                     m_strName;  // +04
    BYTE                        m_by20;     // +20
    DWORD                       m_dw24;     // +24
    DWORD                       m_dw28;     // +28
    DWORD                       m_dw2C;     // +2C
    LVector<ED_Action*>::Type   m_vecAction; // +30
};

C_ASSERT(FIELD_OFFSET(ED_Job, m_strName) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(ED_Job, m_by20) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(FIELD_OFFSET(ED_Job, m_dw24) == (sizeof(void*) == 8 ? 44 : 0x24));
C_ASSERT(FIELD_OFFSET(ED_Job, m_dw2C) == (sizeof(void*) == 8 ? 52 : 0x2C));
C_ASSERT(FIELD_OFFSET(ED_Job, m_vecAction) == (sizeof(void*) == 8 ? 56 : 0x30));
C_ASSERT(sizeof(ED_Job) == (sizeof(void*) == 8 ? 80 : 0x40));
