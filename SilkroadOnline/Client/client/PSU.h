#pragma once
#include "UsedObjectUnLimit.h"

// PSU ('PSU1'): the "[PSU1:NAME,VALUE]" stream (always TARGET_P). RTTI .?AUPSU@@; constructor 0x82DB90
// (dead, inlined into SItemExtraData::ParseExpressionObjects), scalar deleting destructor 0x82DBF0
// (compiler generated).
struct PSU : public UsedObjectUnLimit
{
public:
    PSU()
    {
        m_dw04 = 'PSU1';
    }

    // vftable slot 1, 0x82E430.
    virtual BOOL Parse(const LString& strData, int* pnPos);

    int m_nValue;   // +0x28
};

C_ASSERT(offsetof(PSU, m_nValue) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(sizeof(PSU) == (sizeof(void*) == 8 ? 64 : 0x2C));
