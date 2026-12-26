#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/TimedJobManager.h"

class CMsg;
class CGItem;
class CGObjChar;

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
    virtual void DeleteJobRecord(CTimedJob* pJob);                          // 4
    // CTimedJobManagerForPet::vf05 (0x660660) / vf06 (0x6606C0): the logs of the pet's owner
    // (g_pLogBuilder asserted).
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
