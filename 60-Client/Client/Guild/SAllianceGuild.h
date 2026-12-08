#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SAllianceGuild: a guild of the local alliance (the value of SGuildInfo::mapAllianceGuilds,
// operator new 0x48, CharacterDependentData.cpp). Constructor 0x98C920, destructor 0x98AF80 (the two
// names). Read by CNIFAllianceSlot (name, level), CNIFAllianceGuild and CNIFMultiLetterSlot (name).
struct SAllianceGuild
{
    // 0x98C920
    SAllianceGuild() : dwGuildId(0), byLevel(0), dwMasterRefObjId(0), byMemberCount(0) {}

    DWORD    dwGuildId;         // +0x00 the map key
    LWString strName;           // +0x04
    BYTE     byLevel;           // +0x20 the guild level ("UIIT_STT_LV_LEVEL"; indexes CNIFAllianceGuild's
                                //       member-cap table 15/20/25/35/50 for levels 1..5)
    BYTE     abyReserved21[3];  // +0x21
    LWString strMasterName;     // +0x24 the second name of AddAllianceGuild
    DWORD    dwMasterRefObjId;  // +0x40 the master's character model (its country's kindred icon)
    BYTE     byMemberCount;     // +0x44 the member count (CNIFAllianceGuild: "count/cap")
    BYTE     abyReserved45[3];  // +0x45
};
C_ASSERT(sizeof(SAllianceGuild) == 0x48);
C_ASSERT(offsetof(SAllianceGuild, strName)       == 0x04);
C_ASSERT(offsetof(SAllianceGuild, byLevel)       == 0x20);
C_ASSERT(offsetof(SAllianceGuild, strMasterName) == 0x24);
C_ASSERT(offsetof(SAllianceGuild, dwMasterRefObjId) == 0x40);
C_ASSERT(offsetof(SAllianceGuild, byMemberCount) == 0x44);
