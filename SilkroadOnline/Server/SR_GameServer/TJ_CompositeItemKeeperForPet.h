#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>

#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/TJ_CompositeItemKeeper.h"

// ---------------------------------------------------------------------------------------------
// The composite item keeper of a pet (category 5; the skill keeper is TJ_SkillKeeperForPet.h).

// CTJ_CompositeItemKeeperForPet (vftable 0xB0541C, 16 slots, 0x18 bytes; vector deleting
// destructor 0x6615A0).
class CTJ_CompositeItemKeeperForPet : public CTJ_CompositeItemKeeper
{
public:
    // CTJ_CompositeItemKeeperForPet::ctor (0x65FFB0): the base, then the vftable.
    CTJ_CompositeItemKeeperForPet() {}

    // sub_6600F0 (see CTJ_SkillKeeperForPet).
    virtual BOOL BuildInsertQuery(std::string* pstrQuery);                  // 6
    virtual BOOL BuildDeleteQuery(std::string* pstrQuery);                  // 7 (0x660100)
    // CTJ_CompositeItemKeeperForPet::vf10 (0x65FF70): slot 9, then back to
    // g_TJCompositeItemKeeperForPetPool.
    virtual void __stdcall ReturnToPool();                                  // 10
    // CTJ_CompositeItemKeeperForPet::vf15 (0x660060): only the character status buff ('BCS1')
    // of a pet (a new CBuffCharacterStatusForPet, NULL when new fails); another kind asserts,
    // NULL.
    virtual CCompositeItemWork* CreateWork(DWORD dwKind);                   // 15
};

C_ASSERT(sizeof(CTJ_CompositeItemKeeperForPet) == (sizeof(void*) == 8 ? 48 : 0x18));

// The pool of the pet composite item keepers (0xD15E78; the dynamic initializer sub_660980
// passes no init function and 500 items per block; the name is set by the inlined SetName
// 0x660DC0; defined in TJ_CompositeItemKeeperForPet.cpp). CTimedJobManagerForPet::CreateJob
// reaches Alloc (sub_660B00) through the ICF thunk 0x65FF60.
extern CChunkAllocatorST<CTJ_CompositeItemKeeperForPet> g_TJCompositeItemKeeperForPetPool;

// sub_4D4B80 (pet in eax; sub_467100): CGObjCOS::GetHGP, the HGP of the record (WORD +0x68),
// declared in LogBuilder.h.

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjCOS_Pet.cpp calls.

// sub_4D8BF0 (CGObjCOS_Pet::vf386, CGObjPC::vf386): STORAGE_UPDATE::Read, GObjPC.h.

// GS67: sub_5BDC80 is CParty::NotifyPickedItem (Party.h).

// GS35 / GS36: sub_4FC320 (a pet of the player that can take the item):
// CGObjPC_COSManager::FindSilkPet.
// The party of a player: CGObjPC::GetParty (GObjPC.h).
