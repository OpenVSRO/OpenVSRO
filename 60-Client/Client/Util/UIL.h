#pragma once
#include "Client/Item/UsedObjectLimit.h"

// UIL ('UIL1'): a limited item-use stream. RTTI .?AUUIL@@; constructor 0x82E010 (dead, inlined into
// SItemExtraData::ParseExpressionObjects), scalar deleting destructor 0x82E070 (compiler generated).
struct UIL : public UsedObjectLimit
{
public:
    UIL()
    {
        m_dw04 = 'UIL1';
    }
};

C_ASSERT(sizeof(UIL) == 0x30);
