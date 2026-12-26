#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/ChunkAllocator.h"

class CInstanceTimedJob;
struct PC_BLOCK_1F40;

// CoolTime.cpp: the cool times of a player (CGObjPC +0x1F40). The running cool times of the
// item reference objects (by RefObjID), of the skills (by skill ID) and of the cool time groups
// (the bytes of an item's CoolTimeID, a skill's byte +0x8F) are sCoolTimeInfo entries; the long
// ones (5 minutes and more, sub_64C320; shorter ones when the player leaves) are kept in a
// CInstanceTimedJob record with JobID 100 whose TimeToKeep holds one bit per used slot (the Data columns).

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
    // StartSkillCoolTime are inlined copies of it.
    void Set(DWORD dwNewKind, DWORD dwNewDuration, BYTE byNewGroup, CInstanceTimedJob* pNewRecord);

    DWORD               dwKind;             // +00 the record slot (0: none)
    DWORD               dwDuration;         // +04 ms, 0: over
    DWORD               dwStartTick;        // +08
    BYTE                byGroup;            // +0C the low byte of the cool time ID
    BYTE                ab0D[3];            // +0D
    CInstanceTimedJob*  pRecord;            // +10
};

C_ASSERT(sizeof(sCoolTimeInfo) == 0x14);

// The pool of the cool time entries (0xD159F8; its free list is the CQue<sCoolTimeInfo> of
// 0xD15A04; "CoolTimeInfo"). Defined in TJ_PenaltyKeeper.cpp (initializer 0x64CC50).
extern CChunkAllocatorST<sCoolTimeInfo> g_CoolTimeInfoPool;
