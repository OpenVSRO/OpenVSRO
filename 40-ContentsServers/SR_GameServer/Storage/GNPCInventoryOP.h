#pragma once

#include "GStorageOPPool.h"

// The operations of the inventory of an NPC (storage type 1, GStorageOP.cpp): any item can be
// stored. vftable 0xAEC85C (45 slots), 0x0C bytes; pooled (500, "CGNPCInventoryOP").
class CGNPCInventoryOP : public CGStorageOP
{
public:
    // 0x9856E0 (ReturnConst_1)
    virtual BOOL CanStoreThisItem(CGStorage* pStorage, CGItem* pItem) { return 1; }  // 27

    // CGNPCInventoryOP::vf44 (0x4BB7F0)
    GSTORAGEOP_DECLARE_POOL(CGNPCInventoryOP)
};

C_ASSERT(sizeof(CGNPCInventoryOP) == 0x0C);
