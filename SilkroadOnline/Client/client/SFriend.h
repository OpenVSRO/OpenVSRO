#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SFriend: a messenger contact (the value of CCharacterDependentData::m_mapFriends, operator new 0x28,
// built inline by AddFriend 0x9971C0). Read by CNIFFriendSlot::SetFriend: the name, the character
// model (its country picks the kindred icon) and the online state.
struct SFriend
{
    SFriend() : dwFriendId(0), dwRefObjId(0), byStatus(0) {}

    DWORD    dwFriendId;        // +0x00 the map key
    LWString strName;           // +0x04
    DWORD    dwRefObjId;        // +0x20 the character model (CGlobalDataManager::FindCharacterDataOnDemand)
    BYTE     byStatus;          // +0x24 0 online ("gil_contact_on"), 1 offline ("gil_contact_off")
    BYTE     abyReserved25[3];
};
C_ASSERT(sizeof(SFriend) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(SFriend, strName) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SFriend, dwRefObjId) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(SFriend, byStatus) == (sizeof(void*) == 8 ? 44 : 0x24));
