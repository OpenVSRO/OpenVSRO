#pragma once
#include "UsedObjectLimit.h"

// UQL ('UQL1'): a limited quest-use stream. RTTI .?AUUQL@@; constructor 0x82DDA0 (dead, inlined into
// SItemExtraData::ParseExpressionObjects), scalar deleting destructor 0x82DE00 (compiler generated).
struct UQL : public UsedObjectLimit
{
public:
    UQL()
    {
        m_dw04 = 'UQL1';
    }
};

C_ASSERT(sizeof(UQL) == (sizeof(void*) == 8 ? 64 : 0x30));
