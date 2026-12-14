#pragma once
#include "sDataStream.h"

// UsedObjectLimit: the "[TAG:NAME,A|P,VALUE1,VALUE2]" data stream. Base of UIL, USL and UQL. RTTI
// .?AUUsedObjectLimit@@; constructor 0x82DC40 (dead, inlined), scalar deleting destructor 0x82DCA0
// (compiler generated).
struct UsedObjectLimit : public sDataStream
{
public:
    // vftable slot 1, 0x82E580 (shared by UIL, USL and UQL).
    virtual BOOL Parse(const LString& strData, int* pnPos);

    int m_nValue1;  // +0x28
    int m_nValue2;  // +0x2C
};

C_ASSERT(offsetof(UsedObjectLimit, m_nValue1) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(offsetof(UsedObjectLimit, m_nValue2) == (sizeof(void*) == 8 ? 60 : 0x2C));
C_ASSERT(sizeof(UsedObjectLimit) == (sizeof(void*) == 8 ? 64 : 0x30));
