#pragma once

// SItemEffectEntry.h: one row of itemeffect.txt (the effect an item shows on its owner), the value
// of CItemEffect's tables. Name ours (no RTTI, no vtable). Construction 0x8EC7B0 / destruction
// 0x8EC7E0 / copy 0x95B3B0 / assignment 0x95B5B0 are the implicit members (the two strings; the
// numbers are left as they are). One struct per file.

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, BYTE, WORD

#include "BSLib/PoolStl.h"          // LWString

struct SItemEffectEntry
{
    LWString    strItemCodeName;    // +00 "#section itemcodename" rows: the item's code name (the key)
    LWString    strEffectName;      // +1C the effect (CItemEffect::AttachEffect resolves it by name)
    WORD        wTypeID;            // +38 "#section itemtypeid" rows: the packed TypeID (the key)
    BYTE        byValue3A;          // +3A the row's last column; no ported reader
    BYTE        byPad3B;            // +3B
};

C_ASSERT(FIELD_OFFSET(SItemEffectEntry, strEffectName) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(FIELD_OFFSET(SItemEffectEntry, wTypeID) == (sizeof(void*) == 8 ? 64 : 0x38));
C_ASSERT(FIELD_OFFSET(SItemEffectEntry, byValue3A) == (sizeof(void*) == 8 ? 66 : 0x3A));
C_ASSERT(sizeof(SItemEffectEntry) == (sizeof(void*) == 8 ? 72 : 0x3C));
