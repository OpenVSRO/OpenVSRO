#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof
#include "BSLib/PoolStl.h"          // LString

class CMsgStreamBuffer;

// SCharacterCreateRequest (no RTTI; sizeof 0x34, a stack local of CPSCharacterCreateEurope / China
// OnFadeNotify): the body of the character creation request (0x7007 action 1) - the name, the model,
// the appearance byte and the four starting items.
struct SCharacterCreateRequest
{
    enum { ITEM_COUNT = 4 };

    // 0x84E440: an empty name, everything 0.
    SCharacterCreateRequest();
    // 0x84E390: the name released (the compiler-generated destructor of strName).

    // 0x84E2E0: the name (WORD length + its bytes up to the first NUL), the model, the appearance and
    // the four items. Returns msg.
    CMsgStreamBuffer& Serialize(CMsgStreamBuffer& msg) const;

    LString     strName;                    // +0x00 the multibyte name
    DWORD       dwCharacterRefId;           // +0x1C the chosen model (CCustomInfoManager PART_CHARACTER)
    BYTE        byAppearance;               // +0x20 low nibble / high nibble of the sliders 46 / 47
    BYTE        abReserved21[3];
    DWORD       adwItemRefIds[ITEM_COUNT];  // +0x24 body, legs, foot, weapon
};

C_ASSERT(offsetof(SCharacterCreateRequest, dwCharacterRefId) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SCharacterCreateRequest, byAppearance) == (sizeof(void*) == 8 ? 36 : 0x20));
C_ASSERT(offsetof(SCharacterCreateRequest, adwItemRefIds) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(sizeof(SCharacterCreateRequest) == (sizeof(void*) == 8 ? 56 : 0x34));
