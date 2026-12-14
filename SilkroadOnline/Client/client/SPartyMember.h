#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SPartyMember: one member of the local party (the list element of SPartyInfo::listMembers,
// CharacterDependentData.cpp). Constructor 0x98C7B0, copy-assignment 0x98C850, destructor 0x98AE00
// (the two names). 0x74 bytes. The member functions of CCharacterDependentData find a member by
// m_dwPlayerId and assert a non-empty name ("Incorrect Party Player Info (Name Size == 0)").
struct SPartyMember
{
    // 0x98C7B0: empty names, the scalars 0, the slot index -1.
    SPartyMember()
        : dwModelId(0), dwPlayerId(0), dwLevel(0), nHealth(0), nMaxHealth(0), nMana(0), nMaxMana(0),
          nSlotIndex(-1)
    {
    }

    LWString strName;          // +0x00
    LWString strGuildName;     // +0x1C
    DWORD    dwModelId;        // +0x38 the character model (SetPartyMemberModelId)
    DWORD    dwPlayerId;       // +0x3C the key of the member functions
    DWORD    dwLevel;          // +0x40 (SetPartyMemberLevel)
    int      nHealth;          // +0x44 SetPartyMemberVitals: stored minus one while alive
    int      nMaxHealth;       // +0x48
    int      nMana;            // +0x4C
    int      nMaxMana;         // +0x50
    int      nSlotIndex;       // +0x54 the window slot (-1 none; FindPartyPlayerByIndex key)
    BYTE     bDead;            // +0x58 1: SetPartyMemberVitals got a health of 0
    BYTE     byReserved59;     // +0x59
    WORD     wRegionId;        // +0x5A SetPartyMemberPosition
    float    fPosX;            // +0x5C
    float    fPosY;            // +0x60
    float    fPosZ;            // +0x64
    DWORD    dwPositionExtra;  // +0x68 the last SetPartyMemberPosition argument
    DWORD    dwState1;         // +0x6C SetPartyMemberState
    DWORD    dwState2;         // +0x70
};
C_ASSERT(sizeof(SPartyMember) == (sizeof(void*) == 8 ? 128 : 0x74));
C_ASSERT(offsetof(SPartyMember, strGuildName) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SPartyMember, dwPlayerId) == (sizeof(void*) == 8 ? 68 : 0x3C));
C_ASSERT(offsetof(SPartyMember, nHealth) == (sizeof(void*) == 8 ? 76 : 0x44));
C_ASSERT(offsetof(SPartyMember, nMaxMana) == (sizeof(void*) == 8 ? 88 : 0x50));
C_ASSERT(offsetof(SPartyMember, nSlotIndex) == (sizeof(void*) == 8 ? 92 : 0x54));
C_ASSERT(offsetof(SPartyMember, bDead) == (sizeof(void*) == 8 ? 96 : 0x58));
C_ASSERT(offsetof(SPartyMember, wRegionId) == (sizeof(void*) == 8 ? 98 : 0x5A));
C_ASSERT(offsetof(SPartyMember, fPosX) == (sizeof(void*) == 8 ? 100 : 0x5C));
C_ASSERT(offsetof(SPartyMember, dwState1) == (sizeof(void*) == 8 ? 116 : 0x6C));
C_ASSERT(offsetof(SPartyMember, dwState2) == (sizeof(void*) == 8 ? 120 : 0x70));
