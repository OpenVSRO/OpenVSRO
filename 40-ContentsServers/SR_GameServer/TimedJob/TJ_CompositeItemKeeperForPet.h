#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/Object/GObjCOS.h"
#include "TJ_PenaltyKeeper.h"
#include "SR_GameServer/Char/BuffCharacterStatus.h"
#include "TJ_CompositeItemKeeper.h"
#include "TJ_CharParamKeeper.h"    // CTimedJobManager

class CMsg;

struct STORAGE_UPDATE;

// GObjCOS_Pet.cpp: the base of the pets (the attack pet, CGObjCOS_GoldPet, and the pick-up
// pet, CGObjCOS_SilkPet): the name of the record, the timed jobs of the pet, the pick-up of an
// item and the use of an item from the owner's inventory.

// ---------------------------------------------------------------------------------------------
// CTimedJobManagerForPet (vftable 0xB05480, 0x124 bytes, CGObjCOS_Pet +0x1CE4): the timed jobs
// of a pet. The destructor comes with chunk 95; Clear, Update, CollectUpdateQueries and
// OnJobInserted are CTimedJobManager's (TimedJob.h). The owner (m_pOwner) is the pet; the log
// and message slots go to the pet's owner (CGObjCOS +0x1CD8) and do nothing without one.

class CTimedJobManagerForPet : public CTimedJobManager
{
public:
    // CTimedJobManagerForPet::ctor (0x6603A0, __stdcall): the base, then the vftable.
    CTimedJobManagerForPet();
    // sub_660420 (deleting vf00 0x660400; chunk 95)
    virtual ~CTimedJobManagerForPet();

    // CTimedJobManagerForPet::vf01 (0x660470): category 0 a CTJ_SkillKeeperForPet when the pet
    // can take the skill of the job ID (CTJ_SkillKeeper::CanEngage), category 5 a
    // CTJ_CompositeItemKeeperForPet (both from their pools through the ICF thunks 0x65FE60 /
    // 0x65FF60); any other category asserts and is logged (CP949 "unknown TimedJob"). NULL on
    // failure.
    virtual CTimedJob* CreateJob(BYTE byCategory, int nJobID);              // 1
    // CTimedJobManagerForPet::vf02 (0x6604D0): a new record of instance table 0x12
    // (_TimedJobForPet; a short table vector asserts and passes NULL).
    virtual void* CreateRecord();                                           // 2
    // CTimedJobManagerForPet::vf03 (ICF thunk 0x660700 to 0x463330): an AQ_TimedJobForPet
    // from its pool (AQ_JOB_PARTS Alloc).
    virtual AQ_TimedJob* CreateInsertJob();                                 // 3
    // Slot 4 (DB_Delete_TIMEDJOBFORPET, chunk 110)
    virtual BYTE DeleteJobRecord(CTimedJob* pJob);                          // 4
    // CTimedJobManagerForPet::vf05 (0x660660) / vf06 (0x6606C0): the logs of the pet's owner
    // (g_pLogBuilder asserted). vf05's eax: the owner or LogItem's leftover (nobody reads it).
    virtual void LogItem(BYTE byOperation, BYTE byFrom, BYTE byTo, DWORD dw64, int n68,
                         CGObjChar* pOther, CGItem* pItem, const void* pParam); // 5
    virtual void LogChar(BYTE byOperation, DWORD dw10, DWORD dw14, const char* pszDesc); // 6
    // CTimedJobManagerForPet::vf07 (0x660620) / vf08 (0x660640): the owner's slots 158 / 159;
    // vf07 NULL without the owner (vf08's eax is the pet or the owner's result).
    virtual CMsg* AllocMsg(WORD wOpcode);                                   // 7
    virtual void SendMsg(CMsg* pMsg);                                       // 8
    // CTimedJobManagerForPet::vf09 (0x660710): GameDBJob_Post of the job (nArg2 pushed); FALSE
    // without the owner.
    virtual BOOL PostInsertJob(AQ_TimedJob* pJob, int nArg2);               // 9
};

C_ASSERT(sizeof(CTimedJobManagerForPet) == 0x124);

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
    // through g_PCDataStream (WriteRangeToPCData from the old size)}. eax: the base's or
    // Data2 - 1, else the send's leftover (0 here; the callers ignore it).
    virtual int Slot01();                                                   // 1
    // CBuffCharacterStatusForPet::vf04 (0x660300): CBuffCharacterStatus's slot 4; for Data2 1
    // the size goes down by Data3 (not below 0); a size not above Data3 asserts. The caller
    // ignores eax.
    virtual int Slot04();                                                   // 4
    // CBuffCharacterStatusForPet::vf05 (0x660360): CTimedJob::BuildPetInsertQuery of the job.
    virtual BOOL BuildInsertQuery(std::string* pstrQuery);                  // 5
    // CBuffCharacterStatusForPet::vf06 (0x660380): CTimedJob::BuildPetDeleteQuery of the job.
    virtual BOOL BuildDeleteQuery(std::string* pstrQuery);                  // 6
};

C_ASSERT(sizeof(CBuffCharacterStatusForPet) == 0x14);

// sub_4D4B80 (pet in eax; sub_467100): CGObjCOS::GetHGP, the HGP of the record (WORD +0x68),
// declared in LogBuilder.h.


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

C_ASSERT(sizeof(CTJ_SkillKeeperForPet) == 0x30);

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

C_ASSERT(sizeof(CTJ_CompositeItemKeeperForPet) == 0x18);

// The pools of the two pet keepers (0xD15E18 / 0xD15E78; the dynamic initializers sub_660740 /
// sub_660980 pass no init function and 500 items per block; the names are set by the inlined
// SetName 0x660C40 / 0x660DC0; defined in TJ_CompositeItemKeeperForPet.cpp). CreateJob reaches
// Alloc (sub_6608C0 / sub_660B00) through the ICF thunks 0x65FE60 / 0x65FF60.
extern CChunkAllocatorST<CTJ_SkillKeeperForPet> g_TJSkillKeeperForPetPool;
extern CChunkAllocatorST<CTJ_CompositeItemKeeperForPet> g_TJCompositeItemKeeperForPetPool;

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjCOS_Pet.cpp calls.

// sub_4D8BF0 (CGObjCOS_Pet::vf386, CGObjPC::vf386): Msg_ReadStorageUpdate, GObjPC.h.

// sub_50FA50 (update in edi; CGObjPC::vf386, sub_4F0C90): the storage updater job of the
// update; 1 when it is posted (GObjPC_StorageOp.cpp).
WORD StorageUpdate_Post(STORAGE_UPDATE* pUpdate);

// GS67: sub_5BDC80 is CParty::NotifyPickedItem (Party.h).

// GS35 / GS36: sub_4FC320 (a pet of the player that can take the item):
// CGObjPC_COSManager::FindSilkPet.
// The party of a player: CGObjPC::GetParty (GObjPC.h).
