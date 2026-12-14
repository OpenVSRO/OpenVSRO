#pragma once
#include "sDataStream.h"

// UsedObjectUnLimit: the "[TAG:NAME]" data stream (no target letter, always TARGET_P). Base of UIU and
// USU. RTTI .?AUUsedObjectUnLimit@@; constructor 0x82DA30 (dead, inlined), scalar deleting destructor
// 0x82DA90 (compiler generated).
struct UsedObjectUnLimit : public sDataStream
{
public:
    // vftable slot 1, 0x82E340 (shared by UIU and USU).
    virtual BOOL Parse(const LString& strData, int* pnPos);
};

C_ASSERT(sizeof(UsedObjectUnLimit) == (sizeof(void*) == 8 ? 56 : 0x28));
