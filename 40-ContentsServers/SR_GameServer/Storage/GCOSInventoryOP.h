#pragma once

#include "GStorageOPPool.h"

// The operations of the inventory of a COS (storage type 2, GStorageOP.cpp): only specialty
// goods can be stored. vftable 0xAEC914 (45 slots), 0x0C bytes; pooled (500,
// "CGCOSInventoryOP").
class CGCOSInventoryOP : public CGStorageOP
{
public:
    // CGCOSInventoryOP::vf27 (0x4BB850)
    virtual BOOL CanStoreThisItem(CGStorage* pStorage, CGItem* pItem);            // 27

    // CGCOSInventoryOP::vf44 (0x4BB820)
    GSTORAGEOP_DECLARE_POOL(CGCOSInventoryOP)
};

C_ASSERT(sizeof(CGCOSInventoryOP) == 0x0C);
