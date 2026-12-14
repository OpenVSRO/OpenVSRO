#pragma once

#include "SR_GameServer/UsedObjectLimit.h"

class CMsg;

// CUsedQuestLimit (vftable 0xB05188, 8 slots, 0x1C bytes; chunk 87, UsedItemLimit.cpp; the ctor
// sets m_dw0C to 0).
class CUsedQuestLimit : public CUsedObjectLimit
{
public:
    CUsedQuestLimit();                                                      // 0x6543D0
    virtual ~CUsedQuestLimit();                                             // 0  0x654450 (deleting 0x654430)
    virtual WORD Use(CMsg* pMsg);                                           // 7  0x6544A0: 1
};

C_ASSERT(sizeof(CUsedQuestLimit) == (sizeof(void*) == 8 ? 40 : 0x1C));
