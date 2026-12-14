#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <vector>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/AISquadManager.h"

struct RefHiveRow;

struct RefNestRow;

namespace AI
{

// AIHive.h: AI::CAIHive, the spawn group of the nests of one _RefHive row in a game world, and
// the per instance spawn slots CGameAI builds for it (AIHive.cpp); the game world instances are
// Provided by GS76.


class CNest;

// ---------------------------------------------------------------------------------------------
// The spawn state of one nest of a hive in one game world instance (32 bytes; sub_54BBF0 fills
// it, AI::CNest::BindSlot (sub_560E40) gives it a delay).

struct AI_NEST_SLOT
{
    DWORD           dwLastTime;             // +00 the AI tick of the last spawn / restart
    DWORD           dwDelay;                // +04 the delay after it (ms, without the rate's)
    DWORD           dwCount;                // +08 the monsters of the nest alive
    float           fRate;                  // +0C the hive's spawn rate (percent of the delay
                                            //     taken off)
    DWORD           dwRateDelay;            // +10 the part of the delay the rate took off
    DWORD           bNoRespawnType;         // +14 1 (the nest's Type == 0 when bound)
    DWORD           dwRespawn;              // +18 1 (the nest's Respawn when bound)
    DWORD           dwMaxTotalCount;        // +1C 0 (the nest's MaxTotalCount when bound; one
                                            //     less per spawn of a table monster without
                                            //     respawn)
};

C_ASSERT(sizeof(AI_NEST_SLOT) == 0x20);

// The spawn state of one hive in one game world instance (64 bytes; the vector +18 of the
// instance, indexed by the hive's index +34).
struct AI_HIVE_SLOT
{
    // sub_54A800 (__stdcall; the element constructor of sub_54E540): everything 0 but +28,
    // the AI tick. (The original stores +00 .. +14 twice.)
    AI_HIVE_SLOT()
    {
        dwPCSum = 0;
        dwPCSamples = 0;
        dwPCAverage = 0;
        dwPCHistIndex = 0;
        adwPCHist[0] = 0;
        adwPCHist[1] = 0;
        dwLastStep = g_dwAITick;
        fSpawnRate = 0.0f;
        pSpawnNest = NULL;
        dwPCCount = 0;
        dwSpawned = 0;
        dw34 = 0;
    }

    // The players at the nests (CAIHive::OnSchedule, every 30 s): two samples are averaged into
    // the history, the average of the history is the count.
    DWORD                       dwPCSum;            // +00
    DWORD                       dwPCSamples;        // +04
    DWORD                       dwPCAverage;        // +08
    DWORD                       dwPCHistIndex;      // +0C 0 / 1
    DWORD                       adwPCHist[2];       // +10
    std::vector<AI_NEST_SLOT>   vecNest;            // +18 one per nest of the hive
    DWORD                       dwLastStep;         // +28 the AI tick of the last spawn step
    DWORD                       dwPCCount;          // +2C the average players
    SIZE_T                      dwSpawned;          // +30 the monsters of the hive alive
    SIZE_T                      dw34;               // +34 0 when built
    float                       fSpawnRate;         // +38 the rate the nest slots have
    CNest*                      pSpawnNest;         // +3C the only nest that spawns
                                                    //     (OverwriteMaxTotalCount 1), NULL: all
};

C_ASSERT(FIELD_OFFSET(AI_HIVE_SLOT, vecNest) == 0x18);

C_ASSERT(FIELD_OFFSET(AI_HIVE_SLOT, pSpawnNest) == (sizeof(void*) == 8 ? 80 : 0x3C));

C_ASSERT(sizeof(AI_HIVE_SLOT) == (sizeof(void*) == 8 ? 88 : 0x40));

// ---------------------------------------------------------------------------------------------
// AI::CAIHive (vftable 0xAF9B80, 0x38 bytes)

class __single_inheritance CAIHive;

class CAIHive
{
public:
    // The spawn steps Init binds (+08 normal, +0C OverwriteMaxTotalCount): world ID, instance
    // ID (pushed as DWORDs), the hive slot of the instance. They return 0.
    typedef int (CAIHive::*PFN_STEP)(WORD wWorldID, WORD wInstanceID, AI_HIVE_SLOT* pSlot);

    // sub_55E440 (__stdcall): no reference, no nests; +08 / +0C are left as they are.
    CAIHive();
    // AI::CAIHive::dtor (0x55E530, deleting vf00 0x55E4C0): Release, then the vector and the
    // map (sub_55E4E0).
    virtual ~CAIHive();                                                         // 0

    // sub_55E5B0 (reference in eax, hive in ecx; world ID, index pushed): the nests of the
    // reference in the world; the hive is slot dwIndex of the world instances. 0 without a
    // reference (asserted, Release), for a reference SetRef refuses or without a nest; 1.
    int Init(const RefHiveRow* pRef, WORD wWorldID, DWORD dwIndex);
    // sub_55E770 (reference in eax, hive in esi): the reference; FALSE for KeepMonsterCountType
    // 1 with MonsterCountPerPC 0 or a type from 2 on (asserted). Clamps the reference's
    // SpawnSpeed to its MaxIncrease (asserted).
    BYTE SetRef(const RefHiveRow* pRef);
    // sub_55E7C0 (hive in ecx, nest row in edi; world ID, index pushed): a nest of the row in
    // the region of the world (slot 1 of the nest with the index) goes to the map. 0, 1 without
    // a row (asserted), 2 when the region does not exist, 3 when the nest refused.
    int CreateNest(const RefNestRow* pNestRef, WORD wWorldID, DWORD dwIndex);
    // sub_55EDB0 (hive in esi): the nests are freed (sub_55EDC0), no reference.
    void Release();
    // sub_55EDC0 (__stdcall hive): slot 3, then delete, of every nest of the vector; the map
    // and the vector emptied.
    void ReleaseNests();
    // sub_55EA90 (__thiscall): every nest whose slot is enabled, has respawns (or a count
    // left), is due and below its MaxTotalCount spawns once.
    int SpawnNests(WORD wWorldID, WORD wInstanceID, AI_HIVE_SLOT* pSlot);
    // sub_55EC10 (__thiscall): the due nests (only the slot's spawn nest when set) spawn while
    // the hive is below the reference's OverwriteMaxTotalCount.
    int SpawnNestsOverwrite(WORD wWorldID, WORD wInstanceID, AI_HIVE_SLOT* pSlot);
    // sub_55E910 (slot in eax, hive in ecx; world ID, instance ID pushed): the spawn pass of
    // the hive in one instance: within 1 s of the last step slot 2 of every nest, else the
    // step of +30. Returns 0.
    void Update(AI_HIVE_SLOT* pSlot, WORD wWorldID, WORD wInstanceID);
    // sub_55E9B0 (in eax): the MaxTotalCount of the nests of the map.
    SIZE_T GetNestMaxTotalCount();
    // sub_55EA20 (world ID in eax; __stdcall hive): Start of every nest; FALSE when one fails
    // (CGameAI::StartHives fails).
    BOOL Start(WORD wWorldID);
    // sub_55EEC0 (__stdcall hive, slot; AI::CNest::OnLeave): a monster of the hive left: for
    // OverwriteMaxTotalCount when the hive was full every nest restarts (a random one becomes
    // the spawn nest when the count is 1); one monster less (asserted at 0). Returns 1.
    BYTE OnNestLeave(AI_HIVE_SLOT* pSlot);
    // sub_55EFE0 (in eax): the spawn nest of a new slot for OverwriteMaxTotalCount 1 (the only
    // nest, a random one), else NULL.
    CNest* GetSlotValue();
    // sub_55F080 (hive in eax; ID pushed): the nest of the hive with the ID, NULL without one.
    CNest* FindNest(DWORD dwNestID);
    // sub_55F0E0 (__stdcall hive; world layer, slot pushed): the 30 s pass of the hive in one
    // instance (CGameAI::OnSchedule) for KeepMonsterCountType 1: the players at the nests set
    // the spawn rate. Returns 1.
    int OnSchedule(const WORD* pwWorldInstanceID, AI_HIVE_SLOT* pSlot);
    // sub_55F190 (players in eax, slot in esi; hive pushed): the player average of the slot
    // and the spawn rate (SpawnSpeed per MaxCount players, at most MaxIncrease) of its nests.
    void UpdateSpawnRate(DWORD dwPCCount, AI_HIVE_SLOT* pSlot);

public:
    const RefHiveRow*       m_pRef;                 // +04
    PFN_STEP                m_apfnStep[2];          // +08 SpawnNests, +0C SpawnNestsOverwrite
    std::map<DWORD, CNest*> m_mapNest;              // +10 by NestID (the size is +18)
    std::vector<CNest*>     m_vecNest;              // +1C the nests of the map, in its order
    SIZE_T                  m_dwMaxCount;           // +2C the MaxTotalCount of the nests (per
                                                    //     player for KeepMonsterCountType 1)
    BYTE                    m_bOverwriteMax;        // +30 the reference's OverwriteMaxTotalCount
                                                    //     set: the step of +0C
    BYTE                    m_ab31[3];              // +31
    DWORD                   m_dwIndex;              // +34 the slot of the world instances
};

C_ASSERT(sizeof(CAIHive::PFN_STEP) == sizeof(void*));

C_ASSERT(FIELD_OFFSET(CAIHive, m_mapNest) == (sizeof(void*) == 8 ? 32 : 0x10));

C_ASSERT(FIELD_OFFSET(CAIHive, m_vecNest) == (sizeof(void*) == 8 ? 48 : 0x1C));

C_ASSERT(FIELD_OFFSET(CAIHive, m_dwIndex) == (sizeof(void*) == 8 ? 84 : 0x34));

C_ASSERT(sizeof(CAIHive) == (sizeof(void*) == 8 ? 88 : 0x38));

}  // namespace AI
