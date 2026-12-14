#pragma once

#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LWString

// STeleportGateTexts (no RTTI; name ours): the four tooltip lines of a teleport gate
// (CITeleportGate::m_texts, +0x2E4). The compiler-generated destructor is the out-of-line 0x9E9CF0 the
// gate's destructor and its constructor's unwind call (its constructor 0x9E9CB0 is inlined everywhere
// and dead). CITeleportGate::BuildTooltip lists every non-empty line in this order.
struct STeleportGateTexts
{
    LWString strPartyMaster;   // +0x00 "party master: <name>" of a party gate (ReadSpawnData)
    LWString strUnknown1C;     // +0x1C not written by the gate's own code
    LWString strLevelRange;    // +0x38 the required item's level range
    LWString strItemClass;     // +0x54 the required item's class
};

C_ASSERT(offsetof(STeleportGateTexts, strUnknown1C) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(STeleportGateTexts, strLevelRange) == (sizeof(void*) == 8 ? 64 : 0x38));
C_ASSERT(offsetof(STeleportGateTexts, strItemClass) == (sizeof(void*) == 8 ? 96 : 0x54));
C_ASSERT(sizeof(STeleportGateTexts) == (sizeof(void*) == 8 ? 128 : 0x70));
