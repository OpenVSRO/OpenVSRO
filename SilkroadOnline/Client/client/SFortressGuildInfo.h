#pragma once

#include <windows.h>                // DWORD, C_ASSERT
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LWString

// SFortressGuildInfo: the owner guild of a siege fortress as the fortress war message (0x385F kinds
// 0 / 8) builds it on the stack for the interface (CGInterface 0x7891F0, which hands the name, the id
// and the crest revisions to CGuildManager::AcquireGuild / UpdateGuildEmblems). No RTTI; name ours.
// 0x2C bytes.
struct SFortressGuildInfo
{
    // 0x88F5A0: an empty name, the values 0.
    SFortressGuildInfo()
        : dwGuildId(0)
        , dwCrestRevision(0)
        , dwUnionId(0)
        , dwUnionCrestRevision(0)
    {
    }
    // 0x88ED60: the name's own destructor.

    LWString strGuildName;      // +0x00
    DWORD    dwGuildId;         // +0x1C
    DWORD    dwCrestRevision;       // +0x20 (UpdateGuildEmblems)
    DWORD    dwUnionId;             // +0x24
    DWORD    dwUnionCrestRevision;  // +0x28
};

C_ASSERT(offsetof(SFortressGuildInfo, dwGuildId) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SFortressGuildInfo, dwCrestRevision) == (sizeof(void*) == 8 ? 36 : 0x20));
C_ASSERT(offsetof(SFortressGuildInfo, dwUnionCrestRevision) == (sizeof(void*) == 8 ? 44 : 0x28));
C_ASSERT(sizeof(SFortressGuildInfo) == (sizeof(void*) == 8 ? 48 : 0x2C));
