#pragma once
#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "BSLib/DB/Database.h"             // CDBRecordList
#include "SR_GameServer/AsyncQuery/AsyncQuery_TimedJob.h"
#include "SR_GameServer/BattleArena/BattleArenaInfoFlag.h"
#include "SR_GameServer/Item/UsedItemLimit.h"
#include "TJ_PenaltyKeeper.h"

class CGItem;

class CGObjChar;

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
    virtual BYTE DeleteJobRecord(CTimedJob* pJob) = 0;                      // 4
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
    // eax: the set's head node; every caller ignores it.
    void Clear();
    // sub_655F10 (__stdcall; CGObjPC::vf212, CGObjPC_COSManager::SpawnCOS): the owner, then a
    // job (slot 1 by the record's category and job ID, initialized with slot 3) for every
    // record of the list; the record leaves the list. FALSE when a job fails to initialize
    // (the job goes back to its pool), else TRUE.
    BOOL Init(CGObjChar* pOwner, CDBRecordList* pList);
    // sub_656060 (manager in eax; CGObjPC::vf391, CGObjPC_COSManager::SpawnCOS): slot 12 of
    // every job. Returns the container of the set iterator (&m_setJobs), what the loop leaves
    // in eax.
    std::set<CTimedJob*>* Start();
    // sub_6560C0 (__stdcall; CGObjPC slot 415 / CGObjCOS_Pet::OnTick1s with 1.0): every job
    // runs fElapsed seconds; a job that ends is removed (slot 4), leaves the set and goes back
    // to its pool. Returns &m_setJobs (what the loop leaves in eax).
    std::set<CTimedJob*>* Update(float fElapsed);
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
    // CGObjPC::HasServiceOfKind,
    // CGObjPC::InitStates): 1 when a job's record has the category, else 0.
    int HasJobOfCategory(BYTE byCategory);
    // sub_6563F0 (manager in eax, job pushed; CTJ_PenaltyKeeper's slot 13): the job joins the
    // jobs of kind 7 (OnPKStateChanged) unless it is there ("already registered timed job state
    // handler !!!"). al: the log's or the insert's leftover; the caller ignores it.
    void RegisterPKStateJob(CTimedJob* pJob);                           // 0x6563F0
    // sub_656470 (manager in eax, job in ebx; CTimedJob slot 9): the job leaves each of the
    // kind vectors it is in (std::find + erase). Returns 17 (the loop counter).
    int RemoveFromKinds(CTimedJob* pJob);                               // 0x656470

public:
    CGObjChar*              m_pOwner;                                   // +04
    std::set<CTimedJob*>    m_setJobs;                                  // +08
    std::vector<CTimedJob*> m_avecJobsByKind[TIMED_JOB_KIND_COUNT];     // +14
};

C_ASSERT(FIELD_OFFSET(CTimedJobManager, m_setJobs) == 0x08);

C_ASSERT(FIELD_OFFSET(CTimedJobManager, m_avecJobsByKind) == 0x14);

C_ASSERT(sizeof(CTimedJobManager) == 0x124);

class CTimedJobManagerForPC : public CTimedJobManager
{
public:
    // 0x6566D0 (__stdcall)
    CTimedJobManagerForPC();
    // sub_656750 (scalar deleting 0x656730): the vftable, then the base destructor (the body is
    // empty). eax: the base destructor's.
    virtual ~CTimedJobManagerForPC();

    // Slots 2 .. 9 (0x6567A0 .. 0x656940): a record of the _TIMEDJOB table (instance table 17),
    // AQ_TimedJob, the delete statement through AQ_BrutalQuery, the logs of CLogBuilder, the
    // owner's peer messages (CGObj slots 158 / 159) and GameDBJob_Post.
    virtual void* CreateRecord();                                           // 2
    virtual AQ_TimedJob* CreateInsertJob();                                 // 3
    virtual BYTE DeleteJobRecord(CTimedJob* pJob);                          // 4
    virtual void LogItem(BYTE byOperation, BYTE byFrom, BYTE byTo, DWORD dw64, int n68,
                         CGObjChar* pOther, CGItem* pItem, const void* pParam); // 5
    virtual void LogChar(BYTE byOperation, DWORD dw10, DWORD dw14, const char* pszDesc); // 6
    virtual CMsg* AllocMsg(WORD wOpcode);                                   // 7
    virtual void SendMsg(CMsg* pMsg);                                       // 8
    virtual BOOL PostInsertJob(AQ_TimedJob* pJob, int nArg2);               // 9

    // sub_656500 (manager in eax, state pushed; sub_4E2940 CGObjPC::SetPKState): slot 14 (7,
    // state) of every job of kind 7. The binary leaves the end pointer of that vector in eax
    // (NULL when it never held a job); the only caller returns it from a function the rewrite
    // keeps void, so void here.
    void OnPKStateChanged(int nState);
};

C_ASSERT(sizeof(CTimedJobManagerForPC) == 0x124);

// TJ_PenaltyKeeper.cpp / TJ_CharParamKeeper.cpp (the classes and their pools; category 5 is
// g_TJCompositeItemKeeperPool, TJ_CompositeItemKeeper.h): CChunkAllocatorST<T>::Alloc
// of the pools CreateJob reaches through the ICF thunks (0x651540 /
// 0x651870 / 0x654BF0 / 0x6554C0; the pool's free list address read with rizin).
CTimedJob* TJ_NoneSkillExpDateJob_PoolAlloc();      // 0xD15AB8, category 4 (chunk 76)
CTimedJob* TJ_SpecialTradeKeeper_PoolAlloc();       // 0xD15B18, category 7 (chunk 67)
CTimedJob* TJ_OpenMarketTicketKeeper_PoolAlloc();   // 0xD15D58, category 11 (chunk 67)

// ---------------------------------------------------------------------------------------------
// CTJ_CharParamKeeper (vftable 0xB051EC, 16 slots, 0x30 bytes; ctor 0x650660; pool 0xD15CF8): a
// timed parameter of a character. The record's Data1 is the parameter code (one of the four of
// the map), Data2 the value; while the job runs the parameter is set in the owner's
// CParamKeeper (+0x1EC) under the job ID, at TimeToKeep (an absolute time) it is removed.

// The value of the keeper's map (12 bytes): the slot of m_adwActive, the parameter of the
// character's CParamKeeper and its kind.
struct CHAR_PARAM_KEEPER_ENTRY
{
    DWORD   dwIndex;        // +0
    WORD    wParamID;       // +4
    WORD    w06;            // +6 not set
    int     nKind;          // +8
};

C_ASSERT(sizeof(CHAR_PARAM_KEEPER_ENTRY) == 0x0C);

class CTJ_CharParamKeeper : public CTimedJob
{
public:
    typedef std::map<DWORD, CHAR_PARAM_KEEPER_ENTRY> ParamMap;

    // CTJ_CharParamKeeper::ctor (0x650660): the four slots cleared, the map empty.
    CTJ_CharParamKeeper();
    // sub_650730 (the destructor body of the deleting slot 0 and of sub_65B7F0; chunk 110): the
    // map +0x24 (sub_6506E0), then ~CTimedJob.
    virtual ~CTJ_CharParamKeeper() {}

    // CTJ_CharParamKeeper::vf03 (0x654F30): a NULL manager, owner or record is logged
    // ("CTJ_CharParamKeeper::Create() Parameter has NULL Pointer") and asserted (0); else
    // CTimedJob's slot 3 (with 0), then the map (InitParams). 1, or 0 when the base fails.
    virtual int Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner, ITimedJobCommonData* pRecord,
                           int nArg4);                                      // 3
    // CTJ_CharParamKeeper::vf08 (0x655110): before TimeToKeep (unsigned) the tick grows and the
    // job goes on; then slot 15 ends it (nonzero when slot 15 did not return 1).
    virtual int Update(float fElapsed);                                     // 8
    // CTJ_CharParamKeeper::vf09 (0x6552B0): the four slots cleared, then CTimedJob's slot 9.
    virtual int Slot09();                                                   // 9
    // CTJ_CharParamKeeper::vf10 (0x654EF0): slot 9, then back to g_TJCharParamKeeperPool.
    virtual void __stdcall ReturnToPool();                                  // 10
    // CTJ_CharParamKeeper::vf11 (0x655160): TimeToKeep becomes now. Returns 1.
    virtual int Slot11();                                                   // 11
    // CTJ_CharParamKeeper::vf12 (0x654F90): the parameter of Data1 is set with the value of
    // Data2, 0x325F {owner game ID, job ID, Data1, Data2, seconds left} through the manager and
    // its event 125. The binary returns 1, or 0 for an unknown code (the caller ignores it).
    virtual void Start();                                                   // 12
    // CTJ_CharParamKeeper::vf15 (0x655180): the parameter of Data1 is removed, 0x3261 {owner game
    // ID, job ID, Data1} and the manager's event 127. 1; 0 for an unknown code.
    virtual int OnExpired();                                                // 15

    // sub_6552D0 (keeper in esi; slot 3): the four codes 'thp' (parameter 0x3C), 'urep' (0x100),
    // 'ursp' and 'ures' (0x102), slots 0 .. 3, kind 0; a map without four entries asserts.
    void InitParams();                                                      // 0x6552D0
    // sub_6553C0 (keeper in eax, out in edi, code pushed): the entry of the code into *pEntry;
    // FALSE (asserted) for an unknown code.
    BOOL FindParam(CHAR_PARAM_KEEPER_ENTRY* pEntry, DWORD dwCode);         // 0x6553C0
    // sub_655430 (keeper in eax, parameter in edx, on in ecx; slot, kind, value pushed): when
    // the slot changes state the parameter is set (CParamKeeper::Set) or removed under the job
    // ID.
    void SetParam(WORD wParamID, BOOL bOn, DWORD dwIndex, int nKind, float fValue); // 0x655430
    // sub_655490 (__thiscall end time, now pushed): the seconds from now to the end
    // (CTimeSpan).
    static int GetSecondsLeft(int nEnd, int nNow);                          // 0x655490

public:
    DWORD       m_adwActive[4];     // +14 1 while the parameter of the slot is set
    ParamMap    m_mapParam;         // +24 by code
};

C_ASSERT(FIELD_OFFSET(CTJ_CharParamKeeper, m_adwActive) == 0x14);

C_ASSERT(FIELD_OFFSET(CTJ_CharParamKeeper, m_mapParam) == 0x24);

C_ASSERT(sizeof(CTJ_CharParamKeeper) == 0x30);

// The pool of the char param keepers (0xD15CF8). Provided by the chunk of its initializer.
extern CChunkAllocatorST<CTJ_CharParamKeeper> g_TJCharParamKeeperPool;

// ---------------------------------------------------------------------------------------------
// CTJ_EnterWorldGroupKeeper (vftable 0xB05274, 15 slots, 0x14 bytes; ctor 0x650840, dtor
// 0x6508A0; pool 0xD15DB8): the cool time of a game world group; the job ends at TimeToKeep (an
// absolute time).

class CTJ_EnterWorldGroupKeeper : public CTimedJob
{
public:
    // CTJ_EnterWorldGroupKeeper::ctor (0x650840)
    CTJ_EnterWorldGroupKeeper();
    // sub_6508A0 (the eh vector destructor of the pool): CTimedJob's destructor only.
    virtual ~CTJ_EnterWorldGroupKeeper();                                   // 0

    // CTJ_EnterWorldGroupKeeper::vf03 (0x6557A0): CTimedJob's slot 3 (with 0); with bNew 1 the
    // record's TimeToKeep (seconds) becomes now plus that span. 1, or the base's 0.
    virtual int Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner, ITimedJobCommonData* pRecord,
                           int bNew);                                       // 3
    // CTJ_EnterWorldGroupKeeper::vf08 (0x6558E0): every 10 seconds of the tick the end time is
    // checked; 0 once it is reached.
    virtual int Update(float fElapsed);                                     // 8
    // CTJ_EnterWorldGroupKeeper::vf10 (0x655760): slot 9, then back to
    // g_TJEnterWorldGroupKeeperPool.
    virtual void __stdcall ReturnToPool();                                  // 10
    // CTJ_EnterWorldGroupKeeper::vf12 (0x655820): 0x320C {12, job ID, the seconds to the end}
    // through the manager (nothing sent without a message). The binary returns 1.
    virtual void Start();                                                   // 12
};

C_ASSERT(sizeof(CTJ_EnterWorldGroupKeeper) == 0x14);

// The pool of the world group keepers (0xD15DB8). Provided by the chunk of its initializer.
extern CChunkAllocatorST<CTJ_EnterWorldGroupKeeper> g_TJEnterWorldGroupKeeperPool;
