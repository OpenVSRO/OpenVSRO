#pragma once
#include "Client/Item/UsedObjectUnLimit.h"

// UIU ('UIU1'): an unlimited item-use stream. RTTI .?AUUIU@@; constructor 0x82DF60 (dead, inlined into
// SItemExtraData::ParseExpressionObjects), scalar deleting destructor 0x82DFC0 (compiler generated).
struct UIU : public UsedObjectUnLimit
{
public:
    UIU()
    {
        m_dw04 = 'UIU1';
    }
};

C_ASSERT(sizeof(UIU) == 0x28);
