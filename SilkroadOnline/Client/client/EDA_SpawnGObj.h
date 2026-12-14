#pragma once

#include <windows.h>
#include "Common/Framework/ED_POS.h"
#include "Common/Framework/ED_Action.h"

class CMsg;

// EDA_SpawnGObj (RTTI .?AUEDA_SpawnGObj@@; slots 0xD81E68 Write 0x4EE840 / 0xD81E6C Read 0x4EED80):
// the event daemon action that spawns game objects at a place. 0x27C bytes (ED_Job::Read allocates
// it with operator new(0x27C) and inlines the constructor: the vftable and m_by26C = 0). The client's
// own copy of the game server's action (0x288 bytes there): the server keeps three more fields after
// m_w26E, so the kind-1 fields sit 12 bytes lower here.
struct EDA_SpawnGObj : public ED_Action
{
public:
    enum { MAX_REF_OBJ = 140 };

    // 0x4EE5B0 (inlined in ED_Job::Read).
    EDA_SpawnGObj() : m_by26C(0) {}

    // 0x4EE840 (slot 0): the place, the kind and the kind's fields; FALSE for an unknown kind / mode.
    virtual BOOL Write(CMsg* pMsg);                                         // 0
    // 0x4EED80 (slot 1): as Write, from the message.
    virtual BOOL Read(CMsg* pMsg);                                          // 1

public:
    ED_POS  m_Pos;                      // +008
    BYTE    m_byKind;                   // +018 0 or 1
    BYTE    m_by19;                     // +019
    DWORD   m_dwMode;                   // +01C kind 0: 0 or 1
    BYTE    m_by20;                     // +020 kind 0, mode 0
    BYTE    m_ab21[3];                  // +021
    BYTE    m_byCount;                  // +024 mode 1: the number of m_adwRefObj; mode 0: a value
    BYTE    m_by25;                     // +025 mode 0
    BYTE    m_ab26[2];                  // +026
    DWORD   m_adwRefObj[MAX_REF_OBJ];   // +028 mode 1
    BYTE    m_byPosMode;                // +258 0: m_Pos2 follows
    BYTE    m_ab259[3];                 // +259
    ED_POS  m_Pos2;                     // +25C
    BYTE    m_by26C;                    // +26C
    BYTE    m_by26D;                    // +26D
    WORD    m_w26E;                     // +26E
    DWORD   m_dw270;                    // +270 kind 1
    BYTE    m_by274;                    // +274 kind 1
    BYTE    m_by275;                    // +275
    WORD    m_w276;                     // +276 kind 1
    BYTE    m_by278;                    // +278 kind 1
    BYTE    m_ab279[3];                 // +279
};

C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_Pos) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_byKind) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_dwMode) == (sizeof(void*) == 8 ? 36 : 0x1C));
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_byCount) == (sizeof(void*) == 8 ? 44 : 0x24));
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_adwRefObj) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_byPosMode) == (sizeof(void*) == 8 ? 608 : 0x258));
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_Pos2) == (sizeof(void*) == 8 ? 612 : 0x25C));
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_by26C) == (sizeof(void*) == 8 ? 628 : 0x26C));
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_w26E) == (sizeof(void*) == 8 ? 630 : 0x26E));
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_dw270) == (sizeof(void*) == 8 ? 632 : 0x270));
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_w276) == (sizeof(void*) == 8 ? 638 : 0x276));
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_by278) == (sizeof(void*) == 8 ? 640 : 0x278));
C_ASSERT(sizeof(EDA_SpawnGObj) == (sizeof(void*) == 8 ? 648 : 0x27C));
