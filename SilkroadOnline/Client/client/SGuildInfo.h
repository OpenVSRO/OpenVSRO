#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LWString
#include "SGuildMember.h"
#include "SAllianceGuild.h"
#include "SGuildVote.h"
#include "SHostileGuildInfo.h"

// SGuildInfo: the local guild, CCharacterDependentData +0x148 (inlined accessor 0x9870D0). Constructor
// 0x99BD90 (builds the maps, then runs the four Clear* of CCharacterDependentData on them), destructor
// 0x99B540. 0xB8 bytes.
struct SGuildInfo
{
    // 0x99BD90: builds the maps, then runs the four clears below.
    SGuildInfo();
    // 0x99B540: deletes nothing itself (the clears run from CCharacterDependentData).
    ~SGuildInfo() {}

    // 0x9959E0: delete the members, empty the map, reset the guild id / flags / names.
    void ClearMembers();
    // 0x995AF0: delete the alliance guilds, empty the map.
    void ClearAllianceGuilds();
    // 0x9929C0 (0x992A80 forwards to it from CCharacterDependentData): delete the hostile guild
    // entries through their virtual destructor, empty the map.
    void ClearHostileGuilds();
    // 0x995C30: delete the votes, empty the map.
    void ClearVotes();

    DWORD                                       dwGuildId;          // +0x00 the local guild (0 = none)
    BYTE                                        by04;               // +0x04
    BYTE                                        byLevel;            // +0x05 the guild level 1..5 (1 after ClearGuildMembers)
    BYTE                                        abyReserved06[2];
    DWORD                                       dw08;               // +0x08
    DWORD                                       dwGuildPoints;      // +0x0C the guild points (GP)
    BYTE                                        bySoldierAbilities; // +0x10 the guild soldier abilities bits
                                                                    //        0x01..0x10 (handler 0x88D9C0, CIF_NPCTalk)
    BYTE                                        abyReserved11[3];   // +0x11
    DWORD                                       dwFortressId;       // +0x14 the guild's siege fortress
                                                                    //        (CSOItem::CanUseFortressItem)
    LWString                                    strName;            // +0x18
    LWString                                    strMasterName;      // +0x34 ReadGuildData: the member whose by25 is 0
                                                                    //        (cleared by ClearGuildMembers)
    LWString                                    strNoticeTitle;     // +0x50 the guild notice title (cleared by ClearGuildMembers)
    LWString                                    strNoticeText;      // +0x6C the guild notice text (not cleared by ClearGuildMembers)
    LMap<DWORD, SGuildMember*>::Type            mapMembers;         // +0x88
    LMap<DWORD, SAllianceGuild*>::Type          mapAllianceGuilds;  // +0x94
    LMap<DWORD, SHostileGuildInfo*>::Type       mapHostileGuilds;   // +0xA0 keyed by the war id; the
                                                                    //        values are SHostileGuildWar
    LMap<DWORD, SGuildVote*>::Type              mapVotes;           // +0xAC
};
C_ASSERT(sizeof(SGuildInfo) == (sizeof(void*) == 8 ? 216 : 0xB8));
C_ASSERT(offsetof(SGuildInfo, byLevel)           == 0x05);
C_ASSERT(offsetof(SGuildInfo, bySoldierAbilities) == 0x10);
C_ASSERT(offsetof(SGuildInfo, dwFortressId)      == 0x14);
C_ASSERT(offsetof(SGuildInfo, strName)           == 0x18);
C_ASSERT(offsetof(SGuildInfo, strNoticeText) == (sizeof(void*) == 8 ? 120 : 0x6C));
C_ASSERT(offsetof(SGuildInfo, mapMembers) == (sizeof(void*) == 8 ? 152 : 0x88));
C_ASSERT(offsetof(SGuildInfo, mapAllianceGuilds) == (sizeof(void*) == 8 ? 168 : 0x94));
C_ASSERT(offsetof(SGuildInfo, mapHostileGuilds) == (sizeof(void*) == 8 ? 184 : 0xA0));
C_ASSERT(offsetof(SGuildInfo, mapVotes) == (sizeof(void*) == 8 ? 200 : 0xAC));
