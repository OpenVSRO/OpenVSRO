#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString

// SAttachedEffectInfo (0x10, no RTTI; name ours): one attached skill effect as
// CICharactor::CollectAttachedEffectInfos (0x9D25E0) reports it to the interface.
struct SAttachedEffectInfo
{
    int      nSkillId;      // +0x00
    BYTE     byKind;        // +0x04 0 started by the server, 1 started from a script (pName set)
    BYTE     bDetected;     // +0x05 the character's reveal levels see through the effect's stealth
    WORD     wPad06;        // +0x06
    DWORD    dwParam;       // +0x08 CIDecoSkill +0xC8
    LString* pName;         // +0x0C the script effect's name (kind 1), else NULL
};
C_ASSERT(sizeof(SAttachedEffectInfo) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(SAttachedEffectInfo, bDetected) == 0x05);
C_ASSERT(offsetof(SAttachedEffectInfo, dwParam)   == 0x08);
C_ASSERT(offsetof(SAttachedEffectInfo, pName) == (sizeof(void*) == 8 ? 16 : 0x0C));
