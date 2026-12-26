#pragma once
#include <winsock2.h>
#include <windows.h>
#include <set>
#include <vector>
#include "BSLib/DB/Database.h"             // CDBRecordList
#include "SR_GameServer/AsyncQuery_TimedJob.h"
#include "SR_GameServer/TimedJob.h"

class CGItem;

class CGObjChar;

class CMsg;

// The categories of the timed jobs (the record's Category; CreateJob makes the job class of the
// category, the job's pool in brackets).
enum TIMED_JOB_CATEGORY
{
    TIMED_JOB_SKILL                 = 0,    // CTJ_SkillKeeper: a skill buff kept over logins
    TIMED_JOB_NONE                  = 1,    // no job (CreateJob gives NULL)
    TIMED_JOB_PENALTY               = 2,    // CTJ_PenaltyKeeper: PK / guild leave penalties
    TIMED_JOB_PREMIUM               = 3,    // CTJ_PremiumKeeper: the premium (gold time) ticket
    TIMED_JOB_NONE_SKILL_EXP_DATE   = 4,    // CTJ_NoneSkillExpDateJob
    TIMED_JOB_COMPOSITE_ITEM        = 5,    // CTJ_CompositeItemKeeper: limited use / buff items
    TIMED_JOB_COOL_TIME             = 6,    // CTJ_CoolTimeKeeper: long item / skill cool times
    TIMED_JOB_SPECIAL_TRADE         = 7,    // CTJ_SpecialTradeKeeper
    TIMED_JOB_PREMIUM_9             = 9,    // CTJ_PremiumKeeper as well (nothing tells it apart)
    TIMED_JOB_CHAR_PARAM            = 10,   // CTJ_CharParamKeeper: a timed character parameter
    TIMED_JOB_OPEN_MARKET_TICKET    = 11,   // CTJ_OpenMarketTicketKeeper: the open market ticket
    TIMED_JOB_ENTER_WORLD_GROUP     = 12    // CTJ_EnterWorldGroupKeeper
};

// CTimedJobManager (vftable 0xB04EBC, 10 slots, 0x124 bytes; ctor sub_655970, dtor sub_655A50):
// the timed jobs of a character. The set holds every job; the 17 vectors (eh vector constructor
// of sub_655970, 0x10 each) hold the jobs by kind. Slot 1 (0x6565F0) creates a job by category,
// slots 2 .. 9 are pure (the CMsg / log slots 5 .. 8 are the ones CTimedJob::m_pPeer calls).
// CTimedJobManagerForPC (ctor 0x6566D0, dtor sub_656750) is the player's (CGObjPC +0x1DFC, slot
// 374; OpenMarket.h reads it as CTimedJobManager); CTimedJobManagerForPet (GObjCOS_Pet.h) is the
// pet's (COS slot 374).

class CTimedJobManager
{
public:
    // sub_655970 (__stdcall)
    CTimedJobManager();
    // sub_655A50 (scalar deleting 0x6559E0): the vectors, then the set (sub_655A00). The body
    // is empty. eax: the set destructor's result (the callers are destructors).
    virtual ~CTimedJobManager();                                            // 0

    // CTimedJobManager::vf01 (0x6565F0, inherited by CTimedJobManagerForPC): a job from the
    // pool of the category (0 skill: only when CTJ_SkillKeeper::CanEngage(nJobID, owner)); 1
    // and the unknown categories give NULL (8 and above 12 also assert and log).
    virtual CTimedJob* CreateJob(BYTE byCategory, int nJobID);              // 1
    virtual void* CreateRecord() = 0;                                       // 2
    // Slot 3: a new insert job for a timed job (AQ_TimedJob of the manager's class).
    virtual AQ_TimedJob* CreateInsertJob() = 0;                             // 3
    // Slot 4: the record of a removed job is deleted (CTimedJobManagerForPC: "DELETE _TIMEDJOB
    // WHERE ID = %d").
    virtual void DeleteJobRecord(CTimedJob* pJob) = 0;                      // 4
    // Slot 5 (retn 0x20): an item log of the owner (CLogBuilder::LogItem; the operation, the
    // slots, +64, the 64-bit value from a sign-extended int, the other character, the item and
    // the parameter, the second 64-bit value 0).
    virtual void LogItem(BYTE byOperation, BYTE byFrom, BYTE byTo, DWORD dw64, int n68,
                         CGObjChar* pOther, CGItem* pItem, const void* pParam) = 0; // 5
    // Slot 6 (retn 0x10): a char log of the owner (CLogBuilder::LogChar).
    virtual void LogChar(BYTE byOperation, DWORD dw10, DWORD dw14, const char* pszDesc) = 0; // 6
    // Slots 7 / 8: a message of the owner's peer (CGObj slots 158 / 159).
    virtual CMsg* AllocMsg(WORD wOpcode) = 0;                               // 7
    virtual void SendMsg(CMsg* pMsg) = 0;                                   // 8
    // Slot 9: posts the insert job (the second argument 1); nonzero on success.
    virtual BOOL PostInsertJob(AQ_TimedJob* pJob, int nArg2) = 0;           // 9

    // sub_655AC0 (__stdcall; CGObjPC::Release, CGObjCOS_Pet::Release): the owner is cleared,
    // the vectors are emptied, every job goes back to its pool (slot 10), the set is emptied.
    void Clear();
    // sub_655F10 (__stdcall; CGObjPC::vf212, CGObjPC_COSManager::SpawnCOS): the owner, then a
    // job (slot 1 by the record's category and job ID, initialized with slot 3) for every
    // record of the list; the record leaves the list. FALSE when a job fails to initialize
    // (the job goes back to its pool), else TRUE.
    BOOL Init(CGObjChar* pOwner, CDBRecordList* pList);
    // sub_656060 (manager in eax; CGObjPC::vf391, CGObjPC_COSManager::SpawnCOS): slot 12 of
    // every job (its result is not read).
    void Start();
    // sub_6560C0 (__stdcall; CGObjPC slot 415 / CGObjCOS_Pet::OnTick1s with 1.0): every job
    // runs fElapsed seconds; a job that ends is removed (slot 4), leaves the set and goes back
    // to its pool.
    void Update(float fElapsed);
    // sub_656170 (__stdcall; RenewTradeTimedJob): the first job whose record has category 7
    // and job ID 0 is removed (slot 4), leaves the set and goes back to its pool. The callers
    // ignore eax.
    void RemoveTradeJob();
    // sub_656220 (__thiscall; the BackupDB slots with bit 0x100): the save statement of every
    // job (slot 1) that is not empty is appended to the list.
    void CollectUpdateQueries(TimedJobQueryList* pQueries);
    // sub_656370 (manager in esi, result in ebx, timed job in edi; slot 373 for AQ type 10;
    // TJ_CharParamKeeper.cpp): the inserted timed job gets its record ID.
    BOOL OnJobInserted(DWORD dwResult, CTimedJob* pTimedJob);
    // sub_6508F0 (manager in eax, job pushed; OnJobInserted; TJ_PenaltyKeeper.cpp by the
    // address): the job is in m_setJobs (find).
    BOOL HasJob(CTimedJob* pJob);                                       // 0x6508F0
    // sub_655DA0 (manager in edi, CharID pushed; CGuild::RemoveMember for a member that is not
    // online, through the manager of an online member): a job of category 2, job ID 1 (slot 1)
    // with a new record (slot 2: the CharID, category 2, job ID 1, 259200 seconds, Data1 1, the
    // rest 0, the dirty bits cleared), initialized for the owner (the record freed when the job
    // took none), then an insert job (slot 3) that releases the timed job when the player is not
    // found, posted with slot 9. TRUE when posted (then the insert job's slot 10); FALSE when a
    // step fails (the jobs go back to their pools).
    BOOL AddGuildLeaveJob(DWORD dwCharID);
    // sub_655BE0 (manager in edi, the rest pushed; CGObjPC::RegisterTimedJob,
    // CGObjPC::OffsetPKPenaltyPoint, PC_BLOCK_1F40::StartItemCoolTime / StartSkillCoolTime,
    // sub_5C8B00, sub_5DFA80): a new job of the category and job ID (slot 1) with a new record
    // (slot 2: the owner's CharID (slot 224), the category, job ID, TimeToKeep, Data1 .. Data5,
    // Data6 .. Data8 0, Serial64, JID; the dirty bits cleared), initialized for the owner (the
    // record freed when the job took none) and started (slot 12); then an insert job (slot 3)
    // is initialized and posted (slot 9) and the job joins the set. 1 on success; 0 when a step
    // fails (the jobs go back to their pools).
    int AddJob(int nCategory, int nJobID, int nTimeToKeep, int nData1, int nData2, int nData3,
               int nData4, int nData5, __int64 nSerial64, int nJID);
    // sub_656570 (manager in eax, category in bl; CGObjPC::vf175 / vf176,
    // CGObjPC::HasTimedJobOfCategory,
    // CGObjPC::InitStates): 1 when a job's record has the category, else 0.
    int HasJobOfCategory(BYTE byCategory);
    // sub_6563F0 (manager in eax, job pushed; CTJ_PenaltyKeeper's slot 13): the job joins the
    // jobs of kind 7 (OnPKStateChanged) unless it is there ("already registered timed job state
    // handler !!!").
    void RegisterPKStateJob(CTimedJob* pJob);                           // 0x6563F0
    // sub_656470 (manager in eax, job in ebx; CTimedJob slot 9): the job leaves each of the
    // kind vectors it is in (std::find + erase). Returns 17 (the loop counter).
    int RemoveFromKinds(CTimedJob* pJob);                               // 0x656470

    // sub_411440 / sub_4114D0 (Game.cpp by the address): a job of the category with the job ID.
    BOOL HasJobWithID(BYTE byCategory, int nJobID);
    CTimedJob* FindJobWithID(BYTE byCategory, int nJobID);
    // sub_49A1D0 (manager in eax; CGItemExpendable::vf309): TRUE when an open market ticket
    // has a job ID other than nJobID.
    BOOL HasOtherOpenMarketTicket(int nJobID);
    // sub_49A260 (manager in eax, code in ebx): TRUE when a char param job has the parameter
    // code (its Data1).
    BOOL HasCharParamJob(int nParamCode);
    // sub_49A2F0 (manager in eax; CGObjPC::vf177 .. vf180 ...): the first composite item job
    // with the work kind (Data1, COMPOSITE_WORK_*) and the ID (Data2), NULL when there is none.
    CTimedJob* FindCompositeItemJob(int nWorkKind, int nID);
    // sub_4DD620 (manager in eax; sub_4F14C0): the first char param job of the code
    // CHAR_PARAM_CODE_THP, NULL when there is none.
    CTimedJob* FindThpCharParamJob();
    // sub_477520 (manager in eax, category in bl; CGObjPC::vf175 / vf176,
    // CGItemExpendable::vf309, the open market ...): the first job of the category, NULL when
    // there is none.
    CTimedJob* FindByCategory(BYTE byCategory);

public:
    CGObjChar*              m_pOwner;                                   // +04
    std::set<CTimedJob*>    m_setJobs;                                  // +08
    std::vector<CTimedJob*> m_avecJobsByKind[TIMED_JOB_KIND_COUNT];     // +14
};
