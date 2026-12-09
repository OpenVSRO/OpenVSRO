#pragma once

#include <winsock2.h>
#include <windows.h>
#include "BSLib/StdextHash.h"
#include <map>
#include <set>

#include "BSLib/BSDebug.h"
#include "BSLib/ChunkAllocator.h"
#include "ServerFramework/Trigger.h"            // ServerFramework::CClassTrigger
#include <string>
#include <list>
#include <vector>

class CGObjPC;

class CInstanceTimedJob;

class CSkillData;

struct PC_BLOCK_1F40;

// CoolTime.cpp: the cool times of a player (CGObjPC +0x1F40). The running cool times of the
// item reference objects (by RefObjID), of the skills (by skill ID) and of the cool time groups
// (the bytes of an item's CoolTimeID, a skill's byte +0x8F) are sCoolTimeInfo entries; the long
// ones (5 minutes and more, sub_64C320) are kept in a CInstanceTimedJob record with JobID 100
// whose TimeToKeep holds one bit per used slot (the Data columns).

// sCoolTimeInfo (0x14 bytes; free list CQue<sCoolTimeInfo*>, vftable of the CQue 0xB04ADC).
struct sCoolTimeInfo
{
    // sub_64B7C0 (__thiscall; block pushed): the item cool time leaves its record slot (kind 1:
    // Data1 .. Data5, kind 2: Data6 .. Data8 and Serial64); a record with slots left is written
    // back (AQ_BrutalQuery), an empty one leaves the record set of the block. The record
    // pointer is kept.
    void ReleaseItemRecord(PC_BLOCK_1F40* pBlock);
    // sub_64B930 (__thiscall; block pushed): the same for a skill cool time (kinds 1, 2, 4, 8
    // with two Data columns each, 0x10 Serial64); the record pointer becomes NULL.
    void ReleaseSkillRecord(PC_BLOCK_1F40* pBlock);
    // GetTickCount_wrap_12 (0x64B120; kind in eax, duration in ecx, entry in esi, group and
    // record pushed; StartSkillCoolTime): the entry starts now. The other stores of
    // StartSkillCoolTime are inlined copies of it. eax: the record (ignored).
    void Set(DWORD dwNewKind, DWORD dwNewDuration, BYTE byNewGroup, CInstanceTimedJob* pNewRecord);

    DWORD               dwKind;             // +00 the record slot (0: none)
    DWORD               dwDuration;         // +04 ms, 0: over
    DWORD               dwStartTick;        // +08
    BYTE                byGroup;            // +0C the low byte of the cool time ID
    BYTE                ab0D[3];            // +0D
    CInstanceTimedJob*  pRecord;            // +10
};

C_ASSERT(sizeof(sCoolTimeInfo) == 0x14);

// The cool time block of a player (0x60; ctor sub_64B140, dtor sub_64B2C0). Its class name is not
// known.
struct PC_BLOCK_1F40
{
    typedef std::map<DWORD, sCoolTimeInfo*>             CoolTimeMap;
    typedef stdext::hash_map<BYTE, sCoolTimeInfo*>      GroupMap;

    PC_BLOCK_1F40();                            // sub_64B140
    ~PC_BLOCK_1F40();                           // sub_64B2C0

    // sub_64C040 (CoolTimeID in eax; block, RefObjID pushed): TRUE when the cool time of the
    // first group byte of the ID that has a running entry is over (the entry is ended and the
    // group's slot set to NULL), or of the RefObjID without a CoolTimeID; FALSE while it runs.
    BOOL IsCoolTimeOver(int nCoolTimeID, DWORD dwRefObjID);
    // sub_64C1A0 (skill in eax; block, flag, bAnySkill pushed): TRUE when the skill may be used
    // as far as the cool times go: not a usable skill of the player (unless bAnySkill) or no
    // reuse delay; FALSE during the common delay (+0x50 / +0x54), with nFlag for a chain start
    // skill (activity 2, duration, no chain code) during +0x58 / +0x5C, or while the cool time
    // of the skill's group (+0x8F) or of the skill runs.
    BOOL IsSkillReady(const CSkillData* pSkill, int nFlag, BYTE bAnySkill);

    // sub_64B340 (__stdcall; CGObjPC::vf214): back to the empty state: the owner and the four
    // delay values cleared, every item / skill cool time back to its pool, the record set and
    // the three maps emptied. Returns 1 (the caller ignores it).
    void Clear();
    // sub_64BAE0 (__stdcall; CGObjPC::vf391): 0x3077 to the owner: the item cool times (count
    // BYTE, then RefObjID / duration of every entry with a record), the same for the skill cool
    // times. eax: the owner's SendMsgToPeer result (the caller ignores it).
    // BUG(GS-2050): the counts are the map sizes, the entries without a record are not written.
    void OnEnterWorld();
    // sub_64CC40 (block in eax; sub_59A680 with the owner +0x1F40): the common and chain delays
    // (+0x50 .. +0x5C) cleared. Returns the block.
    PC_BLOCK_1F40* ResetDelays();
    // sub_64C320 (block in ecx; CUsedItemLimit::Use): the cool time of an item: nothing for
    // a duration of 0. Below 5 minutes the item's entry (new from the pool when there is none)
    // runs without a record; from 5 minutes on a free slot of a JobID 100 record (TimeToKeep
    // bits 1 / 2: RefObjID, now, the duration and the serial into Data1 .. Data5 / Data6 ..
    // Data8 and Serial64) keeps it and the record is written back (AQ_BrutalQuery); without
    // such a record a new timed job (category 6, job ID 100) is added through the owner's slot
    // 374. Every non-zero byte of the CoolTimeID points its group entry at the item's entry.
    void StartItemCoolTime(DWORD dwRefObjID, int nCoolTimeID, int nCoolTime, __int64 nSerial);
    // sub_64C700 (block in ecx, skill in edx; CheckSkillPreEngageCondition, the skill action
    // handlers, sub_6232C0): nothing without a skill. The reuse delay of the skill: for a chain
    // start skill (activity 2 with an action duration) the cast and action time scaled by the
    // owner's parameter 140 (percent) plus the rest of the reuse delay after that time, else the
    // reuse delay; the common delay (+0x50 / +0x54) takes the skill's cool time when it has one,
    // the chain delay (+0x58 / +0x5C) the scaled time of a chain start skill. A delay of 0 with
    // the skill's DWORD +0x358 set ends here. Below 5 minutes the skill's entry (new from the
    // pool when there is none) runs without a record; from 5 minutes on a free slot of a JobID
    // 200 record (the TimeToKeep bits 1, 2, 4, 8, 0x10; the skill ID and the time into its Data
    // columns / Serial64) keeps it and the record is written back (AQ_BrutalQuery); without such
    // a record a new timed job (category 6, job ID 200) is added through the owner's slot 374.
    // The group's entry (+0x8F) is set too.
    void StartSkillCoolTime(const CSkillData* pSkill);
    // sub_64B5F0 (remaining ms in eax; block, record, kind, RefObjID, elapsed seconds pushed;
    // RestoreFromRecord): an item cool time of the record restarts with the time left after
    // the elapsed seconds; FALSE for an unknown item, no time or 3 ms and less left. The entry
    // (new from the pool) is set for the RefObjID and for every group byte of the item's
    // CoolTimeID.
    BOOL RestoreItemCoolTime(DWORD dwRemain, CInstanceTimedJob* pRecord, DWORD dwKind,
                             DWORD dwRefObjID, int nElapsed);
    // sub_64B6E0 (elapsed seconds in eax, block in ecx; record, kind, skill ID pushed;
    // RestoreFromRecord): the same for a skill: its reuse delay (a chain start skill without
    // its cast and action time) less the elapsed time; the entry is set for the skill and for
    // its group byte (+0x8F).
    BOOL RestoreSkillCoolTime(int nElapsed, CInstanceTimedJob* pRecord, DWORD dwKind,
                              DWORD dwSkillID);
    // sub_64BC40 (__fastcall: block, record; CTJ_CoolTimeKeeper::Start): every used slot of a
    // JobID 100 record (items: Data1 .. Data5 and Data6 .. Data8 / Serial64) or JobID 200 record
    // (skills: Data1 / Data2 .. Data7 / Data8, Serial64) restarts its cool time; a slot whose
    // time is over is cleared and its TimeToKeep bit dropped. A record with slots left is
    // written back when a slot was cleared (AQ_BrutalQuery) and joins the record set (1);
    // else it leaves the set (0).
    int RestoreFromRecord(CInstanceTimedJob* pRecord);

    CGObjPC*                        m_pOwner;           // +00
    std::set<CInstanceTimedJob*>    m_setRecord;        // +04 the JobID 100 records
    CoolTimeMap                     m_mapItem;          // +10 by RefObjID
    CoolTimeMap                     m_mapSkill;         // +1C by skill ID
    GroupMap                        m_mapGroup;         // +28 by group byte
    DWORD                           m_dwCommonTick;     // +50
    DWORD                           m_dwCommonDelay;    // +54
    DWORD                           m_dwChainTick;      // +58
    DWORD                           m_dwChainDelay;     // +5C
};

C_ASSERT(FIELD_OFFSET(PC_BLOCK_1F40, m_mapItem) == 0x10);

C_ASSERT(FIELD_OFFSET(PC_BLOCK_1F40, m_mapGroup) == 0x28);

C_ASSERT(FIELD_OFFSET(PC_BLOCK_1F40, m_dwCommonTick) == 0x50);

C_ASSERT(sizeof(PC_BLOCK_1F40) == 0x60);

// The pool of the cool time entries (0xD159F8; its free list is the CQue<sCoolTimeInfo> of
// 0xD15A04; "CoolTimeInfo"). Defined in TJ_PenaltyKeeper.cpp (initializer 0x64CC50).
extern CChunkAllocatorST<sCoolTimeInfo> g_CoolTimeInfoPool;

// RocTop.h: leaf functions of the Roc top world (CGameWorld_RocTop, ROCTOP_WORLD_EVENT_HANDLERS,
// CGameSJ_Roc) and of its manager (the static object 0xD159D0, g_pRocTopManager 0xD6A9F8, set
// by sub_649DA0 of chunk 81; the class name is ours).

// The world key the manager keeps at +4 (WORD world ID, WORD layer).
struct ROC_WORLD_KEY
{
    WORD    wWorldID;       // +0
    WORD    wLayer;         // +2
};

class CGObj;

class CGObjChar;

struct GOBJ_PLACE;              // GObj.h

class CManager_D6A9F8
{
public:
    // sub_649DA0 (the dynamic initializer of the static object 0xD159D0): asserts that
    // g_pRocTopManager was NULL and sets it; the world key { 1, 1 }, the list empty (sub_649CE0),
    // then m_dw00 1. +08 and +18 are not initialised (zero as a static object). The atexit
    // destructor (sub_649E30, the list via sub_649D40) is the compiler's.
    CManager_D6A9F8();

    // sub_649E90 (__stdcall manager, layer; CGameSJ_Roc::vf05): the Roc top world INS_ROC_TOP
    // (the reference; logged "Can't open RocTop instance!! reference data is not exists!!" and
    // asserted without one) opens with the layer (OpenWorld); then the notice
    // UIIT_MSG_QUEST_ROC_APPEAR to the shard manager (RocTop_SendNotice).
    void Open(WORD wLayer);                                                 // 0x649E90
    // sub_64A110 (layer in eax, world in ecx, manager in esi): OpenGate; on success the logs
    // "RocTop gate is now opened!!" / "RocWorld opened!", m_dw00 0 and m_n18 8, 1. Else
    // OpenGate's 0.
    BOOL OpenWorld(DWORD dwWorldID, WORD wLayer);                           // 0x64A110
    // sub_64A150 (__stdcall world, layer): the public instance of the world / layer (asserted
    // without one; BindWorldLayer asserted to return the same) gets the gate: the teleport of the
    // structure STORE_RC_TAHOMET_GATE whose link targets GATE_RC_ROC_GATE (case-insensitive;
    // asserted without one) gives the region and position (Get48) of a point of kind 2 in the
    // world / layer; the structure takes the custom teleport (AttachTeleportByCodeNameRef in
    // world 1) and the instance's world object slot 47 gets the key. 1; 0 without the
    // structure, its teleport or the link, or when no structure took the teleport. A world ID
    // of 0xFFFF (low WORD) or above (the DWORD) is asserted.
    static BOOL OpenGate(DWORD dwWorldID, WORD wLayer);                     // 0x64A150
    // sub_649FD0 (__stdcall manager, layer; CGameSJ_Roc::vf07, chunk 110): the Roc top world
    // INS_ROC_TOP (the reference; logged "Can't open RocTop instance!! reference data is not
    // exists!!" and asserted without one) closes with the layer (CloseWorld, the world closed
    // too); then the notice UIIT_MSG_QUEST_ROC_DISAPPEAR to the shard manager.
    void Close(WORD wLayer);                                                // 0x649FD0
    // sub_64A700 (flag in eax, layer in cx, manager in esi, world pushed): CloseGate; when it
    // worked and m_dw00 is not 1 the log "RocTop gate is now closed!!", m_dw00 1 and 1. Else 0.
    BOOL CloseWorld(DWORD dwWorldID, WORD wLayer, int bCloseWorld);         // 0x64A700
    // sub_64A740 (__fastcall world, edx unused; layer and flag pushed): nothing (0) without the
    // public instance of the world / layer. With bCloseWorld 1 the layer is closed in the game
    // world manager (Sub5F75F0) and unbound from the instance ("RocWorld Closed!"). Then the
    // gate teleport of STORE_RC_TAHOMET_GATE in world 1 is detached: its result. A world ID of
    // 0xFFFF or above is asserted.
    static BOOL CloseGate(DWORD dwWorldID, WORD wLayer, int bCloseWorld);   // 0x64A740

    // sub_64A990 (out in eax, manager in ecx; CGameWorld_RocTop::vf16 and the OnUpdate /
    // OnTimer_Second_WorldClosed handlers): a copy of the world key +4. Returns pOut.
    ROC_WORLD_KEY* GetWorldKey(ROC_WORLD_KEY* pOut);
    // sub_64ABA0 (manager in ecx; the OnUpdate / OnSealStoneSpawnMonsterDead handlers): the
    // counter +0x18 is 0 or less (signed).
    BOOL IsCounter18Empty();
    // sub_64ABB0 (manager in eax; OnSealStoneSpawnMonsterDead): the counter +0x18 loses one.
    // eax: this.
    CManager_D6A9F8* DecrementCounter18();                                  // 0x64ABB0
    // CGameWorld_RocTop::SetField_0x1 (0x64A980; CGameWorld_RocTop::CheckWorldLayer): the world
    // key (WORD world, WORD layer) of the open Roc top world. Returns it.
    DWORD SetWorldKey(DWORD dwKey);
    // The Roc world helpers of the event handlers (no manager object; RocTop.obj by address).
    // sub_64A9A0 (world key in edi; the code name and the place by value; the OnUpdate /
    // OnTimer handlers of the Roc worlds): a monster of the code name at the place in the world
    // / layer of the key (SpawnMonster: no owner, angle and radius 0, the flags the low four bits
    // of the reference's byte +0x89, bNotify 1). NULL without the world, the layer, the
    // reference or its AI; else SpawnMonster's result.
    static CGObj* SpawnMonster(const ROC_WORLD_KEY* pKey, std::string strCodeName,
                               GOBJ_PLACE place);                   // 0x64A9A0
    // sub_64ABC0 (__stdcall; the OnDead / OnRocDead handlers): a structure NPC of the code name
    // (a new record of instance table 27 with its RefObjID, raw; the ID asserted) for the world
    // / layer (CGObjFactory::CreateNPC). NULL without the table, the reference or when the NPC
    // cannot be created (the record goes back to the table).
    static CGObjChar* CreateStruct(const std::string* pCodeName, DWORD dwWorldLayer); // 0x64ABC0
    // sub_64AD00 (__stdcall world key, kind, value, text; the OnUpdate / OnTimer_Second /
    // OnSealStoneSpawnMonsterDead handlers): every object of the layer gets 0x300C: kind 0
    // {0x0C14, byValue}, 1 {0x0C15, byValue}, 2 {0x0C16, the text}; kind 3 releases the message
    // and calls slot 196 (EnterScriptMode) with the text and byValue; another kind releases it
    // and asserts. Nothing without the world or the layer. eax: a leftover (void here).
    static void SendToLayer(DWORD dwWorldLayer, BYTE byKind, BYTE byValue,
                            const std::string* pText);              // 0x64AD00
    // sub_64AEE0 (__stdcall world key; ROCTOP OnUpdate): every user of the layer of the key that
    // is in that world / layer (slot 5) goes (slot 222, mode 2) to world / layer 1 / 1 at the
    // point of the gate teleport of STORE_RC_TAHOMET_GATE (its code name GATE_RC_MOUNTAIN_GATE
    // by CompareStringA, asserted otherwise). Nothing without the structure, its teleport
    // (asserted after the name check), the world or the layer.
    static void ExpelUsersToMountainGate(const ROC_WORLD_KEY* pKey);   // 0x64AEE0


public:
    DWORD           m_dw00;         // +00 1 after sub_649DA0, 0 once the world opened
    ROC_WORLD_KEY   m_WorldKey;     // +04 { 1, 1 } after sub_649DA0
    DWORD           m_dw08;         // +08 the first member of the object sub_649CE0 builds
    std::list<DWORD> m_list0C;      // +0C (its element type comes with the chunk of its users)
    int             m_n18;          // +18 8 once the world opened
};

C_ASSERT(FIELD_OFFSET(CManager_D6A9F8, m_list0C) == 0x0C);

C_ASSERT(FIELD_OFFSET(CManager_D6A9F8, m_WorldKey) == 0x04);

C_ASSERT(FIELD_OFFSET(CManager_D6A9F8, m_n18) == 0x18);

// 0xD6A9F8, set by the constructor of the static object g_RocTopManager (0xD159D0).
extern CManager_D6A9F8* g_pRocTopManager;

extern CManager_D6A9F8 g_RocTopManager;

// sub_5FCFC0 (__cdecl; GameWorld_Siege.obj by the address; the Roc top handlers): the manager,
// asserted (and returned NULL) without one.
inline CManager_D6A9F8* GetSingleton_CRocTopManager()
{
    if (!g_pRocTopManager)
        BSAssertFail();
    return g_pRocTopManager;
}

// sub_64AC80 (text in edi; CGameWorld_RocTop::vf16, the OnUpdate handler, sub_649E90,
// sub_649FD0): 0x7808 to the shard manager carrying 0x300C, WORD 0x0C16 and the text (the notices
// UIIT_MSG_QUEST_ROC_APPEAR / _DISAPPEAR). Returns the ReleaseMsg result, 0 without a packet.
LONG RocTop_SendNotice(const std::string& strText);

// TimedJob.h: CTimedJob (vftable 0xB04EEC, 15 slots, 0x14 bytes), the base of the timed jobs of
// a player or a pet (CTJ_CharParamKeeper, CTJ_CoolTimeKeeper, CTJ_NoneSkillExpDateJob, ...).
// The IDA function 0x650970 holds the destructor and the bodies of slots 6, 7 and 9.

class CMsg;

class CGObjChar;

class AQ_TimedJob;

class CTimedJobManager;

struct ITimedJobCommonData;

class CTimedJob
{
public:
    // sub_650930 (job in eax; the constructors of the CTJ_* jobs)
    CTimedJob();
    // 0x650970 (scalar deleting 0x650950): the vftable, then the body of slot 9 (0x650BA0).
    virtual ~CTimedJob();                                                   // 0

    // Slot 1 (0x650C90): the string is cleared; a record with an ID gets its update statement
    // (CDBRecord::BuildUpdate, -1). eax: that result, the record's ID 0 or the clear result.
    virtual INT_PTR BuildSaveQuery(std::string* pstrQuery);                 // 1
    // Slot 2 (0x650C20): the record (asserted, and asserted to have no ID yet) gets the ID.
    virtual void SetRecordID(int nID);                                      // 2
    // Slot 3 (0x650C50; CTimedJobManager::Init): the manager, the owner and the record are set
    // (the record asserted unset before), then slot 13. Returns 1.
    virtual int Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner, ITimedJobCommonData* pRecord,
                           int nArg4);                                      // 3
    // Slots 4 / 5 (0x6500A0 / 0x6500B0): the record's TimeToKeep / Data1.
    virtual int GetTimeToKeep();                                            // 4
    virtual int GetData1();                                                 // 5
    // Slot 6 (0x650980): "{?=CALL _ADDTIMEDJOB (...)}" of the record into the string. FALSE
    // (asserted) for an owner that is no player or a failed format.
    virtual BOOL BuildInsertQuery(std::string* pstrQuery);                  // 6
    // Slot 7 (0x650AF0): "DELETE _TIMEDJOB WHERE ID = %d" of the record into the string. FALSE
    // (the first asserted) for an owner that is no player or a record without an ID.
    virtual BOOL BuildDeleteQuery(std::string* pstrQuery);                  // 7
    // Slot 8: the job runs fElapsed seconds; nonzero while it goes on.
    virtual int Update(float fElapsed) = 0;                                 // 8
    // Slot 9 (0x650BA0): the record goes back to its table (with a shard DB; a record without a
    // table is logged), the job leaves the kind vectors of its manager, the owner and the tick
    // are cleared. eax: 17 from the vector loop, or the manager pointer when it is NULL.
    virtual int Slot09();                                                   // 9
    // Slot 10 (__stdcall: the job pushed): the job goes back to the pool of its class.
    virtual void __stdcall ReturnToPool() = 0;                              // 10
    // Slot 11 (ReturnConst_0_6 0x559C70, shared code): 0.
    virtual int Slot11();                                                   // 11
    // Slot 12 (pure): starts the job (CTimedJobManager::Start). The slots return 1; the only
    // caller ignores it.
    virtual void Start() = 0;                                               // 12
    // Slot 13 (nullsub_1 0x66B100): empty.
    virtual int Slot13();                                                   // 13
    // Slot 14 (empty in the base, 0x9371F0): a state of the owner changed (kind, value;
    // CTimedJobManagerForPC::OnPKStateChanged passes kind 7).
    virtual void OnOwnerStateChanged(int nKind, int nValue);                // 14

public:
    void*   m_pOwner;       // +04 the object whose slot 7 slot 6 calls
    void*   m_pRecord;      // +08 the record (ITimedJobCommonData*, CTimedJob::GetRecord)
    float   m_f0C;          // +0C
    CTimedJobManager* m_pPeer; // +10 the manager (its slot 7 allocates, slot 8 sends)

public:
    // Former free functions (R4b2, CTimedJob placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    ITimedJobCommonData* GetRecord();                       // rewrite helper
    // sub_655640 (__thiscall on the time to keep, now pushed; TJ_CharParamKeeper.cpp): the
    // seconds from now to the time to keep (a CTimeSpan of the difference, copied out).
    static int GetRemainSeconds(int nTimeToKeep, int nNow); // 0x655640
    // sub_650C00 (job in eax; formerly TimedJob_GetRecordID): slot 24 (GetID) of the record, 0
    // without a record.
    int GetRecordID();                                      // 0x650C00

    // sub_65FC60 (job in ecx, string in ebx; slot 6 of the pet jobs, CBuffCharacterStatusForPet
    // slot 5; TJ_SkillKeeperForPet.cpp): "{?=CALL _ADDTIMEDJOBFORPET (...)}" of the record (CharID,
    // category, job ID, TimeToKeep, Data1 .. Data8, Serial64) into the string. FALSE (asserted)
    // for no job, an owner that is no pet or a failed format.
    static BOOL BuildPetInsertQuery(CTimedJob* pJob, std::string* pstrQuery); // 0x65FC60
    // DB_Delete_TIMEDJOBFORPET (0x65FDC0; job in esi, string pushed; slot 7 of the pet jobs
    // through 0x660100): "DELETE _TIMEDJOBFORPET WHERE ID = %d" of the record ID into the
    // string. FALSE (asserted) for no job, an owner that is no pet or a failed format; FALSE
    // without a record ID.
    static BOOL BuildPetDeleteQuery(CTimedJob* pJob, std::string* pstrQuery); // 0x65FDC0
};

C_ASSERT(sizeof(CTimedJob) == 0x14);

// The record of a timed job (+8). R4b2: formerly TimedJob_GetRecord (AsyncQuery_TimedJob.h).
inline ITimedJobCommonData* CTimedJob::GetRecord()
{
    return (ITimedJobCommonData*)m_pRecord;
}

// ---------------------------------------------------------------------------------------------
// CTJ_SkillKeeper (vftable 0xB04F2C, 15 slots, 0x30 bytes; ctor 0x6500C0; pool 0xD15A58): a
// timed skill of a player (a mall buff): Start casts the skill on the owner for the time left,
// Update counts it down (a record with Data2 1 keeps an end time, else the seconds left) and
// saves the record every 300 seconds; the job ends the buff when the time is over.
// CTJ_SkillKeeperForPet inherits slots 1, 8, 9 and 12.

class CTJ_SkillKeeper : public CTimedJob
{
public:
    // 0x6500C0 (__thiscall); the trigger's constructor (CClassTrigger_CTJ_SkillKeeper::ctor
    // 0x656960, chunk 59) sets its slot 1 target to OnTrigger.
    CTJ_SkillKeeper();

    // CTJ_SkillKeeper::vf01 (0x6514A0): nothing without a record ID; an active job saves its
    // record (CTimedJob's slot 1), an ended one deletes it ("DELETE _TIMEDJOB WHERE ID = %d").
    // eax: the record ID 0, the base result or the string.
    virtual INT_PTR BuildSaveQuery(std::string* pstrQuery);                 // 1
    // CTJ_SkillKeeper::vf08 (0x6511D0): m_bActive.
    virtual int Update(float fElapsed);                                     // 8
    // CTJ_SkillKeeper::vf09 (0x650D20): CTimedJob's slot 9, then the tick and the stop request
    // are cleared. eax: the base result.
    virtual int Slot09();                                                   // 9
    // CTJ_SkillKeeper::vf10 (0x650CE0): slot 9, then back to g_TJSkillKeeperPool.
    virtual void __stdcall ReturnToPool();                                  // 10
    // CTJ_SkillKeeper::vf12 (0x650E70): see the class comment. Always 1.
    virtual void Start();                                                   // 12

    // sub_651480 (the trigger's slot 1): kind 1 stops the job at the next Update (no buff end
    // there: m_bStopRequested). Always 0.
    int OnTrigger(DWORD dwKind, DWORD dwArg);
    // sub_650D40 (skill ID in eax, ecx unused, character in ebx): a target block of the skill
    // (its duration capped at 'dura' with an assert) passes CheckSkillPreEngageCondition_2 (kind
    // 255); else the error goes to the player's COS owner (0xB070 {2, error}) or the character's
    // skill block (SendError). TRUE without an error.
    static BOOL CanEngage(DWORD dwSkillID, CGObjChar* pChar);

public:
    DWORD                                           m_bActive;          // +14 1 after the ctor
    DWORD                                           m_bStopRequested;   // +18
    float                                           m_fTick;            // +1C
    ServerFramework::CClassTrigger<CTJ_SkillKeeper> m_Trigger;          // +20
};

C_ASSERT(FIELD_OFFSET(CTJ_SkillKeeper, m_bActive) == 0x14);

C_ASSERT(FIELD_OFFSET(CTJ_SkillKeeper, m_Trigger) == 0x20);

C_ASSERT(sizeof(CTJ_SkillKeeper) == 0x30);

// The pool of the skill keepers (0xD15A58; defined in TJ_CharParamKeeper.cpp with its initializer
// 0x657000; the AllocItemBlock body 0x65A210 is the template's).
extern CChunkAllocatorST<CTJ_SkillKeeper> g_TJSkillKeeperPool;

// ---------------------------------------------------------------------------------------------
// CTJ_PenaltyKeeper (vftable 0xB0504C, 19 slots, 0x18 bytes; ctor 0x6503C0, dtor 0x650420; pool
// 0xD15B88): the timed penalties of a player by the record's JobID: 0 the PK penalty (the
// TotalPK goes down by one every 172800 seconds (two days) of the penalty time; Data1 keeps the
// packed start time), 1 .. 5 and 7 .. 10 timed states that end at the record's TimeToKeep (an
// absolute time; 3 .. 5 are reported to the player as 0x320C). JobID 6 and others assert.

// CTJ_SpecialTradeKeeper (vftable 0xB0509C, 0x14 bytes; ctor 0x650470; pool 0xD15B18,
// category 7): the special trade time of a player. Job ID 0 lasts 36500 days and a minute, job
// ID 1 ten minutes; any other job ID asserts. Chunk 67.
class CTJ_SpecialTradeKeeper : public CTimedJob
{
public:
    // CTJ_SpecialTradeKeeper::ctor (0x650470): CTimedJob's constructor, then the vftable.
    CTJ_SpecialTradeKeeper();
    // The destructor (sub_6504D0, a forwarder to CTimedJob's slot 9) is CTimedJob's.

    // CTJ_SpecialTradeKeeper::vf03 (0x6518C0): CTimedJob's slot 3 with 0; with nArg4 (BYTE) 1
    // the record's TimeToKeep becomes now plus the time of the job ID. 1, or 0 when the base
    // fails or for another job ID (asserted).
    virtual int Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner, ITimedJobCommonData* pRecord,
                           int nArg4);                                      // 3
    // CTJ_SpecialTradeKeeper::vf08 (0x651A30): the time adds up in +0C; every 10 seconds a job
    // ID 1 ends (0) once the TimeToKeep is reached, else 10 is taken off; 1.
    virtual int Update(float fElapsed);                                     // 8
    // CTJ_SpecialTradeKeeper::vf10 (0x651880): slot 9, then back to g_TJSpecialTradeKeeperPool.
    virtual void __stdcall ReturnToPool();                                  // 10
    // CTJ_SpecialTradeKeeper::vf12 (0x651970): job ID 1 sends 0x320C {7, the seconds to the
    // TimeToKeep} to the owner (1); job ID 0 nothing (1); another asserts (0).
    virtual void Start();                                                   // 12
};

C_ASSERT(sizeof(CTJ_SpecialTradeKeeper) == 0x14);

extern CChunkAllocatorST<CTJ_SpecialTradeKeeper> g_TJSpecialTradeKeeperPool;   // 0xD15B18

// CTJ_NoneSkillExpDateJob (vftable 0xB04F7C, 15 slots, 0x20 bytes; ctor 0x6501B0; pool 0xD15AB8,
// category 4): an item time limit of a player that is no skill (the record's JobID, TimeToKeep
// an absolute time, Data1). Start announces it (0x3209), Update reports the time left every
// m_dwInterval seconds (0x320A) and the end (0x320B). Chunk 76.
class CTJ_NoneSkillExpDateJob : public CTimedJob
{
public:
    // CTJ_NoneSkillExpDateJob::ctor (0x6501B0): CTimedJob's constructor, then the vftable,
    // m_bActive 1 and m_dwInterval 3600 (m_fTick is left as the pool gave it).
    CTJ_NoneSkillExpDateJob();

    // CTJ_NoneSkillExpDateJob::vf08 (0x6516A0): while now (unsigned) is not past the
    // TimeToKeep the time adds up in m_fTick; past m_dwInterval (as a float) the interval is
    // taken off and 0x320A {JobID, the seconds left, Data1} goes to the owner. Past the
    // TimeToKeep m_bActive becomes 0 and 0x320B {JobID, Data1} goes out. Returns m_bActive.
    virtual int Update(float fElapsed);                                     // 8
    // CTJ_NoneSkillExpDateJob::vf09 (0x651590): CTimedJob's slot 9, then m_fTick 0. eax: the
    // base result.
    virtual int Slot09();                                                   // 9
    // CTJ_NoneSkillExpDateJob::vf10 (0x651550): slot 9, then back to
    // g_TJNoneSkillExpDateJobPool.
    virtual void __stdcall ReturnToPool();                                  // 10
    // CTJ_NoneSkillExpDateJob::vf12 (0x6515A0): m_fTick 0; past the TimeToKeep m_bActive 0
    // (1). Else 0x3209 {JobID, the seconds left, Data1}; a JobID other than 0 asserts and the
    // packet is released unsent (0), JobID 0 sets m_dwInterval 3600 and m_bActive 1 and sends
    // it (1). The packet is not checked for NULL there. The only caller ignores eax.
    virtual void Start();                                                   // 12

    // sub_6517F0 (__stdcall job): the seconds from now to the TimeToKeep, 0 when it is not in
    // the future (CDateTime / CTimeSpan).
    int GetRemainSeconds();

public:
    DWORD   m_bActive;      // +14 1 after the ctor
    float   m_fTick;        // +18
    DWORD   m_dwInterval;   // +1C 3600
};

C_ASSERT(FIELD_OFFSET(CTJ_NoneSkillExpDateJob, m_bActive) == 0x14);

C_ASSERT(sizeof(CTJ_NoneSkillExpDateJob) == 0x20);

extern CChunkAllocatorST<CTJ_NoneSkillExpDateJob> g_TJNoneSkillExpDateJobPool;    // 0xD15AB8

// CTJ_OpenMarketTicketKeeper (vftable 0xB05234, 0x14 bytes; ctor 0x650790; pool 0xD15D58,
// category 11): the open market ticket of a player (the record's JobID is the service's RefID).
// Chunk 67.
class CTJ_OpenMarketTicketKeeper : public CTimedJob
{
public:
    // CTJ_OpenMarketTicketKeeper::ctor (0x650790): CTimedJob's constructor, then the vftable.
    CTJ_OpenMarketTicketKeeper();

    // CTJ_OpenMarketTicketKeeper::vf03 (0x655510): a NULL manager, owner or record is logged
    // ("CTJ_OpenMarketTicketKeeper::Create() Parameter has NULL Pointer") and asserted: 0;
    // else CTimedJob's slot 3 with 0 (its result as a BOOL).
    virtual int Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner, ITimedJobCommonData* pRecord,
                           int nArg4);                                      // 3
    // CTJ_OpenMarketTicketKeeper::vf08 (0x6555F0): before the TimeToKeep (unsigned) the time
    // adds up in +0C: 1; then End: 0 when it worked, else 1.
    virtual int Update(float fElapsed);                                     // 8
    // CTJ_OpenMarketTicketKeeper::vf10 (0x6554D0): slot 9, then back to
    // g_TJOpenMarketTicketKeeperPool.
    virtual void __stdcall ReturnToPool();                                  // 10
    // CTJ_OpenMarketTicketKeeper::vf12 (0x655560): 0x3530 {job ID, seconds left} to the owner.
    virtual void Start();                                                   // 12

    // sub_655670 (job in esi): the ticket ends: the open market goods of the service and the
    // owner's JID are updated (COpenMarketMgr::UpdateOpenMarketGoods), 0x3532 {job ID} to the
    // owner (asserted when none is allocated), the item log 0xA9 of the record; 1. 0 (asserted)
    // without an owner.
    int End();
};

C_ASSERT(sizeof(CTJ_OpenMarketTicketKeeper) == 0x14);

extern CChunkAllocatorST<CTJ_OpenMarketTicketKeeper> g_TJOpenMarketTicketKeeperPool; // 0xD15D58

class CTJ_PenaltyKeeper : public CTimedJob
{
public:
    // CTJ_PenaltyKeeper::ctor (0x6503C0): m_bActive 1.
    CTJ_PenaltyKeeper();
    // sub_650420 (the eh vector destructor of the pool): CTimedJob's destructor only.
    virtual ~CTJ_PenaltyKeeper();                                           // 0

    // CTJ_PenaltyKeeper::vf01 (0x652300): JobID 0 stores the packed local time in Data1 first;
    // then CTimedJob's slot 1 (another JobID asserts before it).
    virtual INT_PTR BuildSaveQuery(std::string* pstrQuery);                 // 1
    // CTJ_PenaltyKeeper::vf03 (0x651B20): CTimedJob's slot 3 (with 0), then by JobID: 0 needs
    // a player owner (asserted, 0) and stops the job (logged) while the player still has PK
    // penalty points; with bNew 1 the others get the TimeToKeep now + 3 days (1), 7 days (2),
    // the record's TimeToKeep seconds (3 .. 5), 7 days (7), 1 day (8, 9) or 3 days (10).
    // Returns the base's 0, 1, or 0 after an assert for an unknown JobID.
    virtual int Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner, ITimedJobCommonData* pRecord,
                           int bNew);                                       // 3
    // CTJ_PenaltyKeeper::vf08 (0x652080)
    virtual int Update(float fElapsed);                                     // 8
    // CTJ_PenaltyKeeper::vf10 (0x651AE0): slot 9, then back to g_TJPenaltyKeeperPool.
    virtual void __stdcall ReturnToPool();                                  // 10
    // CTJ_PenaltyKeeper::vf12 (0x651D30)
    virtual void Start();                                                   // 12
    // CTJ_PenaltyKeeper::vf13 (0x652220): with a manager, JobID 0 registers the job for the PK
    // state changes (CTimedJobManager::RegisterPKStateJob); an unknown JobID asserts.
    virtual int Slot13();                                                   // 13
    // CTJ_PenaltyKeeper::vf14 (0x652270): JobID 0, kind 7 with the state 2 (the low byte): the
    // job stops while the player has PK penalty points, else "kek! PenaltyKeeper State Error".
    virtual void OnOwnerStateChanged(int nKind, int nValue);                // 14
    // CTJ_PenaltyKeeper::vf15 .. vf18 (0x652390 .. 0x652430): the TotalPK (sign-extended) and
    // the PKPenaltyPoint of the owner's record, CGObjPC::ClearPK and CGObjPC::OffsetTotalPK;
    // an owner that is not a player asserts (0).
    virtual int GetTotalPK();                                               // 15
    virtual void ClearPK(BOOL bSave);                                       // 16
    virtual int OffsetTotalPK(int nAmount, BOOL bSave);                     // 17
    virtual int GetPKPenaltyPoint();                                        // 18

public:
    DWORD   m_bActive;      // +14 1 after the ctor; 0 stops the job
};

C_ASSERT(FIELD_OFFSET(CTJ_PenaltyKeeper, m_bActive) == 0x14);

C_ASSERT(sizeof(CTJ_PenaltyKeeper) == 0x18);

// The pool of the penalty keepers (0xD15B78, the free-list limit 0xD15B88 that Free tests; the
// dynamic initializer 0x6576C0 passes no init function, 500 items per block and the name
// "CTJ_PenaltyKeeper"; defined in TJ_PenaltyKeeper.cpp; the AllocItemBlock body 0x65AB70 is the
// template's).
extern CChunkAllocatorST<CTJ_PenaltyKeeper> g_TJPenaltyKeeperPool;

// ---------------------------------------------------------------------------------------------
// CTimedJobManager (vftable 0xB04EBC, 10 slots, 0x124 bytes; ctor sub_655970, dtor sub_655A50):
// the timed jobs of a character. The set holds every job; the 17 vectors (eh vector constructor
// of sub_655970, 0x10 each) hold the jobs by kind. Slot 1 (0x6565F0) creates a job by kind,
// slots 2 .. 9 are pure (the CMsg / log slots 5 .. 8 are the ones CTimedJob::m_pPeer calls).
// CTimedJobManagerForPC (ctor 0x6566D0, dtor sub_656750) is the player's (CGObjPC +0x1DFC, slot
// 374; OpenMarket.h reads it as CTimedJobManager); CTimedJobManagerForPet (GObjCOS_Pet.h) is the
// pet's (COS slot 374).

const int TIMED_JOB_KIND_COUNT = 17;

typedef std::list<std::string> TimedJobQueryList;
