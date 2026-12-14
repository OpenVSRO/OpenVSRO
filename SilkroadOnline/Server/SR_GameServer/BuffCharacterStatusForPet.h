#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>

#include "SR_GameServer/BuffCharacterStatus.h"

// ---------------------------------------------------------------------------------------------
// CBuffCharacterStatusForPet (vftable 0xB05460, 7 slots, 0x14 bytes; ctor 0x660120, dtor
// 0x6601A0, both inline): the character status buff of a pet's composite job. A record with
// Data2 1 is the inventory extension of the pet: Data3 slots are added at the start and taken
// off at the end. Slots 2 / 3 are CBuffCharacterStatus's. Chunk 76.

class CBuffCharacterStatusForPet : public CBuffCharacterStatus
{
public:
    CBuffCharacterStatusForPet() {}
    virtual ~CBuffCharacterStatusForPet() {}                                // 0

    // CBuffCharacterStatusForPet::vf01 (0x6601F0): CBuffCharacterStatus's slot 1; for Data2 1
    // the pet's inventory size grows by Data3 (CGStorage::SetSize) and the pet's timed job
    // manager (slot 374) sends 0x30C9 {the pet's game ID, 2, the new size, then the new slots
    // through g_PCDataStream (WriteRangeToPCData from the old size)}.
    virtual void OnStart();                                                 // 1
    // CBuffCharacterStatusForPet::vf04 (0x660300): CBuffCharacterStatus's slot 4; for Data2 1
    // the size goes down by Data3 (not below 0); a size not above Data3 asserts.
    virtual void OnEnd();                                                   // 4
    // CBuffCharacterStatusForPet::vf05 (0x660360): CTimedJob::BuildPetInsertQuery of the job.
    virtual BOOL BuildInsertQuery(std::string* pstrQuery);                  // 5
    // CBuffCharacterStatusForPet::vf06 (0x660380): CTimedJob::BuildPetDeleteQuery of the job.
    virtual BOOL BuildDeleteQuery(std::string* pstrQuery);                  // 6
};

C_ASSERT(sizeof(CBuffCharacterStatusForPet) == (sizeof(void*) == 8 ? 32 : 0x14));
