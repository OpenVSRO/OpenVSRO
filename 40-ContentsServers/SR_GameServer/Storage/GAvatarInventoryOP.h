#pragma once

#include "GStorageOPPool.h"

// The operations of the avatar inventory of a player (storage type 5, GStorageOP.cpp): the
// avatar slots 0 .. 4. vftable 0xAEC9CC (45 slots), 0x0C bytes; pooled (500,
// "CGAvatarInventoryOP"). Slot 27 stays the base's 0x559000.
class CGAvatarInventoryOP : public CGStorageOP
{
public:
    // CGAvatarInventoryOP::vf31 (0x4BBCD0)
    virtual void RefreshEquipParamEntryForPC(CGStorage* pStorage, DWORD dwArg);   // 31
    // CGAvatarInventoryOP::vf34 (0x4BB8A0)
    virtual BOOL CheckAvatarsetIntegrity(CGStorage* pStorage);                    // 34
    // CGAvatarInventoryOP::vf37 (0x4BBD60)
    virtual void CheckRentalItemValidity(CGStorage* pStorage);                    // 37
    // CGAvatarInventoryOP::vf43 (0x4BBE60)
    virtual void UpdateRentItemInEquipSlot(CGStorage* pStorage);                  // 43

    // CGAvatarInventoryOP::vf44 (0x4BB870)
    GSTORAGEOP_DECLARE_POOL(CGAvatarInventoryOP)
};

C_ASSERT(sizeof(CGAvatarInventoryOP) == 0x0C);
