#pragma once
#include "UsedObjectUnLimit.h"

// USU ('USU1'): an unlimited skill-use stream. RTTI .?AUUSU@@; constructor 0x82DAE0 (dead, inlined into
// SItemExtraData::ParseExpressionObjects), scalar deleting destructor 0x82DB40 (compiler generated).
struct USU : public UsedObjectUnLimit
{
public:
    USU()
    {
        m_dw04 = 'USU1';
    }
};

C_ASSERT(sizeof(USU) == (sizeof(void*) == 8 ? 56 : 0x28));
