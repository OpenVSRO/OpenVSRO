#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LHashMap, LMap, LWString
#include "SPartyMember.h"

class CGFontTexture;

// SPartyInfo: the local party, CCharacterDependentData +0x20 (inlined accessor 0x986F50). Constructor
// 0x99BA00, destructor 0x99B230. 0x60 bytes.
struct SPartyInfo
{
    // 0x99BA00
    SPartyInfo()
        : dw00(1), dw04(0), dw08(1), by0C(0), bLocalIsLeader(0), bActive(0), byReserved0F(0),
          nMemberCount(0), dwLeaderId(0), dw18(0), dwPartyId(0)
    {
    }

    DWORD                                       dw00;            // +0x00 1
    DWORD                                       dw04;            // +0x04 0
    DWORD                                       dw08;            // +0x08 1
    BYTE                                        by0C;            // +0x0C AddPartyMember: labels the name "*" + name
    BYTE                                        bLocalIsLeader;  // +0x0D SetPartyLeader: the local
                                                                 //        player leads
    BYTE                                        bActive;         // +0x0E a party exists (0x987070)
    BYTE                                        byReserved0F;    // +0x0F
    int                                         nMemberCount;    // +0x10 at most 8 ("party usernum > 8")
    DWORD                                       dwLeaderId;      // +0x14 the party master
    DWORD                                       dw18;            // +0x18
    LList<SPartyMember>::Type                   listMembers;     // +0x1C
    // +0x28: the name label of each member, keyed by the member name (a CGFontTexture each, freed
    // through its virtual destructor). The bucket vector starts with nine entries (0x990CB0).
    LHashMap<LWString, CGFontTexture*>::Type    hashNameLabels;  // +0x28
    // +0x50: the name of each member keyed by its player id (AddPartyMember writes it,
    // RemovePartyMember erases it, CollectPartyObjects walks it). Constructor 0x53E510.
    LMap<DWORD, LWString>::Type                 mapMemberNames;  // +0x50
    DWORD                                       dwPartyId;       // +0x5C the local party
                                                                 //        (CITeleportGate owner test)
    // (+0x48 / +0x4C are the hash map's own mask / max-index words; the original constructor's
    // stores of 1 there are the hash map's initialisation.)
};
C_ASSERT(sizeof(SPartyInfo) == (sizeof(void*) == 8 ? 136 : 0x60));
C_ASSERT(sizeof(LHashMap<LWString, CGFontTexture*>::Type) == (sizeof(void*) == 8 ? 64 : 0x28));
C_ASSERT(offsetof(SPartyInfo, nMemberCount)   == 0x10);
C_ASSERT(offsetof(SPartyInfo, dwLeaderId)     == 0x14);
C_ASSERT(offsetof(SPartyInfo, listMembers) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SPartyInfo, hashNameLabels) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(SPartyInfo, mapMemberNames) == (sizeof(void*) == 8 ? 112 : 0x50));
C_ASSERT(offsetof(SPartyInfo, dwPartyId) == (sizeof(void*) == 8 ? 128 : 0x5C));
