#pragma once
#include "Client/Item/UsedObjectLimit.h"

// USL ('USL1'): a limited skill-use stream. RTTI .?AUUSL@@; constructor 0x82DCF0 (dead, inlined into
// SItemExtraData::ParseExpressionObjects), scalar deleting destructor 0x82DD50 (compiler generated).
struct USL : public UsedObjectLimit
{
public:
    USL()
    {
        m_dw04 = 'USL1';
    }
};

C_ASSERT(sizeof(USL) == 0x30);
