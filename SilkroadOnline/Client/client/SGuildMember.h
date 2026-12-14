#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SGuildMember: a member of the local guild (the value of SGuildInfo::mapMembers, operator new 0x7C,
// CharacterDependentData.cpp). Constructor 0x98AE90, destructor 0x98AEE0 (the three names). Read by
// CIFMessageBox (the name-grant question), CSOItem::CanUseFortressItem (the authority bits),
// CNIFContributionSlot, CNIFMultiLetterSlot and CNIFGuildUserSlot.
struct SGuildMember
{
    // 0x98AE90
    SGuildMember()
        : dwMemberId(0), dwRefObjId(0), byLevel(1), byPosition(0), byStatus(0), bConnectNoticed(0), dw28(0), dwGrantRights(0),
          dwDonatedPoints(0), dwWarKills(0), dwWarDeaths(0), dwRank(0), byAuthority(0)
    {
    }

    DWORD    dwMemberId;        // +0x00 the map key
    LWString strName;           // +0x04
    DWORD    dwRefObjId;        // +0x20 the character model (its country picks the kindred icon)
    BYTE     byLevel;           // +0x24 the character level (AddGuildMember: its fourth argument)
    BYTE     byPosition;        // +0x25 0 the guild master, 5 staff, 10 a member (CNIFGuildWnd)
    BYTE     byStatus;          // +0x26 0 online, 1 offline
    BYTE     bConnectNoticed;   // +0x27 the connect message was shown (AddGuildMember: 1 while online)
    DWORD    dw28;              // +0x28
    DWORD    dwGrantRights;     // +0x2C the granted rights bits 0x01..0x10 (CNIFGuildGrantPow; 0x04 is the limited one)
    DWORD    dwDonatedPoints;   // +0x30 shown by CNIFContributionSlot (control 505); the rank key
    DWORD    dwWarKills;        // +0x34 guild-war kills (CNIFGuildWar::OnGuildWarKill; not set by the constructor)
    DWORD    dwWarDeaths;       // +0x38 guild-war deaths (CNIFGuildWar::OnGuildWarKill; not set by the constructor)
    DWORD    dwRank;            // +0x3C the contribution rank (RecomputeGuildMemberRanks: 1 for the
                                //        most points, equal points share a rank); shown by
                                //        CNIFContributionSlot (control 504)
    LWString strNickName;       // +0x40
    BYTE     byAuthority;       // +0x5C the role / authority bits: 1, 2, 4, 8, 16, 32 (the role-name
                                //        texts 0xD9348C ...; CSOItem tests the fortress bits)
    BYTE     abyReserved5D[3];  // +0x5D
    LWString strSiegeAuthority; // +0x60 the fortress role title of byAuthority (AddGuildMember)
};
C_ASSERT(sizeof(SGuildMember) == (sizeof(void*) == 8 ? 144 : 0x7C));
C_ASSERT(offsetof(SGuildMember, strName) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SGuildMember, dwRefObjId) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(SGuildMember, byLevel) == (sizeof(void*) == 8 ? 44 : 0x24));
C_ASSERT(offsetof(SGuildMember, dwDonatedPoints) == (sizeof(void*) == 8 ? 56 : 0x30));
C_ASSERT(offsetof(SGuildMember, dwRank) == (sizeof(void*) == 8 ? 68 : 0x3C));
C_ASSERT(offsetof(SGuildMember, strNickName) == (sizeof(void*) == 8 ? 72 : 0x40));
C_ASSERT(offsetof(SGuildMember, byAuthority) == (sizeof(void*) == 8 ? 104 : 0x5C));
C_ASSERT(offsetof(SGuildMember, strSiegeAuthority) == (sizeof(void*) == 8 ? 112 : 0x60));
