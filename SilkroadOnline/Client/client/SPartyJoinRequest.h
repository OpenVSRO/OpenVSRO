#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "SPartyMemberPacket.h"

// SPartyJoinRequest: a party match join request as the handler of 0x706D (0x884660) reads it and
// hands it to CIFPartyMatchReqJoin::SetRequest (by value; CIFPartyMatchReqJoin keeps a copy at
// +0x7C0): the applicant's masteries, its object kind and its party member record. Constructor
// 0x6600A0. No RTTI; name ours. 0x74 bytes.
struct SPartyJoinRequest
{
    enum { OBJECT_KIND_DEFAULT = 4 };   // CICharactor::KIND_DEFAULT: the guild name is shown

    // 0x6600A0: the member record constructed, then Reset.
    SPartyJoinRequest()
    {
        Reset();
    }

    // (0x6600A0 after the member constructor; inlined again by CIFPartyMatchReqJoin::OnCreate): every
    // field zero, the kind 4, the member's name empty (its guild name and +0x43 / +0x46 stay).
    void Reset()
    {
        dw00 = 0;
        dwMastery1 = 0;
        dwMastery2 = 0;
        byObjectKind = OBJECT_KIND_DEFAULT;
        member.strName.clear();
        member.dwPlayerId = 0;
        member.dwModelId = 0;
        member.byLevel = 0;
        member.byHealthMana = 0;
        member.wRegionId = 0;
        member.nPosX = 0;
        member.nPosY = 0;
        member.nPosZ = 0;
        member.dw60 = 0;
        member.by41 = 0;
        member.dwPositionExtra = 0;
        member.dwState1 = 0;
        member.dwState2 = 0;
    }

    DWORD               dw00;           // +0x00 (stored, not shown)
    DWORD               dwMastery1;     // +0x04 the applicant's masteries (CGlobalDataManager::FindMasteryData)
    DWORD               dwMastery2;     // +0x08
    BYTE                byObjectKind;   // +0x0C the applicant's job kind (CICharactor::GetObjectKind)
    BYTE                abyPad0D[3];    // +0x0D
    SPartyMemberPacket  member;         // +0x10 the applicant
};

C_ASSERT(sizeof(SPartyJoinRequest) == (sizeof(void*) == 8 ? 128 : 0x74));
C_ASSERT(offsetof(SPartyJoinRequest, byObjectKind) == 0x0C);
C_ASSERT(offsetof(SPartyJoinRequest, member)       == 0x10);
