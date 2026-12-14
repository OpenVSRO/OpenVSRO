#pragma once

// SHostileGuildWar.h: a hostile-guild-war entry (RTTI .?AUSHostileGuildWar@@ : SHostileGuildInfo,
// vftable 0xDE1288, 1 slot). Adds 5 POD fields over the base. Built by the factory sub_999260
// (operator new(0x40), CharacterDependentData.cpp). Obj in SHostileGuildWar.cpp (ctor 0x98CA20,
// dtor body 0x98B020, deleting dtor 0x98B9C0). The index swaps ctor/dtor; real roles used here.

#include <windows.h>

#include "client/SHostileGuildInfo.h"

struct SHostileGuildWar : public SHostileGuildInfo
{
    // 0x98CA20
    SHostileGuildWar();
    // 0x98B020 (scalar deleting dtor 0x98B9C0)
    virtual ~SHostileGuildWar();                                               // 0

    BYTE    byWarFlag;          // +2C factory: def+8
    BYTE    byPad2D[3];         // +2D
    DWORD   dwScoreMine;        // +30 def+0x18 / +0x1C (side chosen by own guild id)
    DWORD   dwScoreOther;       // +34 def+0x1C / +0x18
    DWORD   dwField38;          // +38 def+0xC
    DWORD   dwField3C;          // +3C def+4
};

C_ASSERT(FIELD_OFFSET(SHostileGuildWar, byWarFlag) == (sizeof(void*) == 8 ? 56 : 0x2C));
C_ASSERT(FIELD_OFFSET(SHostileGuildWar, dwScoreMine) == (sizeof(void*) == 8 ? 60 : 0x30));
C_ASSERT(sizeof(SHostileGuildWar) == (sizeof(void*) == 8 ? 80 : 0x40));
