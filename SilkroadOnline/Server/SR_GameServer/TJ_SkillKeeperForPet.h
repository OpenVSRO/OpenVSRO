#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>

#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/TJ_SkillKeeper.h"

// ---------------------------------------------------------------------------------------------
// The timed jobs of a pet (chunk 87): the skill keeper (category 0) and the composite item
// keeper (category 5) with their pools. Slot 6 of both is sub_6600F0
// (CTimedJob::BuildPetInsertQuery), slot 7 DB_Delete_TIMEDJOBFORPET_wrap (0x660100, chunk 110).

// CTJ_SkillKeeperForPet (vftable 0xB053DC, 15 slots, 0x30 bytes; vector deleting destructor
// 0x661540).
class CTJ_SkillKeeperForPet : public CTJ_SkillKeeper
{
public:
    // CTJ_SkillKeeperForPet::ctor (0x65FEB0): the base, then the vftable.
    CTJ_SkillKeeperForPet() {}

    // sub_6600F0 (one body with CTJ_CompositeItemKeeperForPet's slot 6): the
    // _ADDTIMEDJOBFORPET query (CTimedJob::BuildPetInsertQuery).
    virtual BOOL BuildInsertQuery(std::string* pstrQuery);                  // 6
    virtual BOOL BuildDeleteQuery(std::string* pstrQuery);                  // 7 (0x660100)
    // CTJ_SkillKeeperForPet::vf10 (0x65FE70): slot 9, then back to g_TJSkillKeeperForPetPool.
    virtual void __stdcall ReturnToPool();                                  // 10
};

C_ASSERT(sizeof(CTJ_SkillKeeperForPet) == (sizeof(void*) == 8 ? 88 : 0x30));

// The pool of the pet skill keepers (0xD15E18; the dynamic initializer sub_660740 passes no init
// function and 500 items per block; the name is set by the inlined SetName 0x660C40; defined in
// TJ_SkillKeeperForPet.cpp). CTimedJobManagerForPet::CreateJob reaches Alloc (sub_6608C0)
// through the ICF thunk 0x65FE60.
extern CChunkAllocatorST<CTJ_SkillKeeperForPet> g_TJSkillKeeperForPetPool;
