#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "EngineCommon/MemPool.h"   // CMemPool (the pool of the updates)

class CICharactor;

// SHealthUpdate (no RTTI; name ours): a pooled pending health change of a character. The skill-result
// code hands it to CICharactor::QueueHealthUpdate (0x9D1A50) while hits are still to be shown
// (nPendingHits > 0); once they have played, the character applies dwHealth and returns the record
// to its pool (ReturnToPool 0xA560B0). The records come from g_poolHealthUpdate (16-byte elements).
struct SHealthUpdate
{
    // 0xA56130 (index ReleaseHandle, owner free): one hit holding the update has been shown (the hit's
    // SSkillResult::pRef); the last one hands the update to its owner (CICharactor::ProcessHealthUpdates), or
    // back to the pool when the owner is gone.
    void Release();
    // 0xA560B0 (index PoolReleaseHandle, lib:pool): pOwner (when given) takes dwHealth, then the record goes
    // back to g_poolHealthUpdate.
    void ReturnToPool(CICharactor* pOwner);

    int   nPendingHits;   // +0x00 > 0 while hits of the update are still to be shown
    DWORD dwHealth;       // +0x04 the health after the update
    DWORD dwOwnerGID;     // +0x08 the character the update belongs to
    DWORD dwReserved0C;   // +0x0C never touched (the pool element is 16 bytes)
};
C_ASSERT(offsetof(SHealthUpdate, dwHealth)   == 0x04);
C_ASSERT(offsetof(SHealthUpdate, dwOwnerGID) == 0x08);
C_ASSERT(sizeof(SHealthUpdate) == 0x10);

// 0x0110A8D8 (static constructor 0xD77200, tag "BED001", 100 per block): the pending health updates.
typedef CMemPool<0x4245443030310000ui64, SHealthUpdate, 100, 1> HealthUpdatePool;
extern HealthUpdatePool g_poolHealthUpdate;
