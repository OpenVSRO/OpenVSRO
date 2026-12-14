#pragma once
#include "sDataStream.h"

// BUFF_ITEM ('BFI1'): the "[BFI1:NAME,A|P,VALUE]" stream. RTTI .?AUBUFF_ITEM@@; constructor 0x82DE50
// (dead, inlined into SItemExtraData::ParseExpressionObjects), scalar deleting destructor 0x82DEB0
// (compiler generated).
struct BUFF_ITEM : public sDataStream
{
public:
    BUFF_ITEM()
    {
        m_dw04 = 'BFI1';
    }

    // vftable slot 1, 0x82E730.
    virtual BOOL Parse(const LString& strData, int* pnPos);

    int m_nValue;   // +0x28
};

C_ASSERT(offsetof(BUFF_ITEM, m_nValue) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(sizeof(BUFF_ITEM) == (sizeof(void*) == 8 ? 64 : 0x2C));
