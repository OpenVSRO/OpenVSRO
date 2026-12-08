#pragma once

// SHostileGuildInfo.h: the base record of a hostile-guild entry (RTTI .?AUSHostileGuildInfo@@,
// vftable 0xDE1280, 1 slot). Leaf struct; only ever built as the base sub-object of
// SHostileGuildWar (factory sub_999260, CharacterDependentData.cpp). Obj in SHostileGuildInfo.cpp
// (ctor 0x98C9B0, dtor body 0x98AFE0, deleting dtor 0x98B9A0). The index swaps ctor/dtor; the real
// roles are used here.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString

struct SHostileGuildInfo
{
    // 0x98C9B0
    SHostileGuildInfo();
    // 0x98AFE0 (scalar deleting dtor 0x98B9A0)
    virtual ~SHostileGuildInfo();                                              // 0

    DWORD       dwGuildWarID;           // +04 factory: sGuildWarDef.dwGuildWarID (def[0])
    DWORD       dwHostileGuildID;       // +08 opponent guild id (the def side != own guild id)
    LWString    strHostileGuildName;    // +0C
    BYTE        bActive;                // +28 factory writes 1
};

C_ASSERT(FIELD_OFFSET(SHostileGuildInfo, dwHostileGuildID) == 0x08);
C_ASSERT(FIELD_OFFSET(SHostileGuildInfo, strHostileGuildName) == 0x0C);
C_ASSERT(FIELD_OFFSET(SHostileGuildInfo, bActive) == 0x28);
C_ASSERT(sizeof(SHostileGuildInfo) == 0x2C);
