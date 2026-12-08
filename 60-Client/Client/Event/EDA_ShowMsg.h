#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"              // LVector, LString
#include "ClientNet/ED_Action.h"

class CMsg;

// EDA_ShowMsg (RTTI .?AUEDA_ShowMsg@@; slots 0xD81EB0 Write 0x4F1FB0 / 0xD81EB4 Read 0x4F4490): the
// event daemon action that shows up to ten texts. 0x1C bytes (ED_Job::Read allocates it with
// operator new(0x1C) and inlines the constructor 0x4F1E60). The client's own copy of the game
// server's action, with pooled strings.
struct EDA_ShowMsg : public ED_Action
{
public:
    enum { MAX_TEXT = 10 };

    // 0x4F1E60 (inlined in ED_Job::Read): the vftable and an empty text vector.
    EDA_ShowMsg() {}

    // 0x4F1FB0 (slot 0): m_by08, the text count BYTE, then each text.
    virtual BOOL Write(CMsg* pMsg);                                         // 0
    // 0x4F4490 (slot 1): as Write, from the message.
    virtual BOOL Read(CMsg* pMsg);                                          // 1

public:
    BYTE                    m_by08;     // +08
    LVector<LString>::Type  m_vecText;  // +0C
};

C_ASSERT(FIELD_OFFSET(EDA_ShowMsg, m_by08) == 0x08);
C_ASSERT(FIELD_OFFSET(EDA_ShowMsg, m_vecText) == 0x0C);
C_ASSERT(sizeof(EDA_ShowMsg) == 0x1C);
