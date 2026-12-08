#pragma once

#include "GStorageOPPool.h"

// The operations of the guild storage (storage type 4, GStorageOP.cpp). vftable 0xAECB3C (45
// slots), 0x0C bytes; pooled (500, "CGGuildChestOP").
class CGGuildChestOP : public CGStorageOP
{
public:
    // sub_4BC070
    virtual BOOL CanStoreThisItem(CGStorage* pStorage, CGItem* pItem);            // 27

    // CGGuildChestOP::vf44 (0x4BC040)
    GSTORAGEOP_DECLARE_POOL(CGGuildChestOP)
};

C_ASSERT(sizeof(CGGuildChestOP) == 0x0C);
