#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString

// SStructureStageEffect: one effect of a damage stage of a structure (the CICATStruct visual record,
// element of SStructureVisual::avecEffect, the vector FindStageEffects 0x5315A0 returns; 52 bytes,
// appended by AddStageEffect 0x5337D0). CICATStruct::SetEffectStage hands each one to the model's palette modifier (ICompoundObj
// slot 51). Field names past the effect name are the argument positions they fill.
struct SStructureStageEffect
{
    // Values of nTransition: when the effect starts.
    enum
    {
        TRANSITION_ANY     = 0,   // on every stage change
        TRANSITION_RISING  = 1,   // the stage grew
        TRANSITION_FALLING = 2,   // the stage shrank
        TRANSITION_FIRST   = 3,   // the first stage after the spawn
    };

    float    afParam00[3];    // +0x00 the row's three floats, passed by address (4th palette-modifier
                              //       argument)
    LString  strEffectName;   // +0x0C the effect (2nd argument)
    DWORD    dwParam28;       // +0x28 the row's integer (7th argument)
    DWORD    dwParam2C;       // +0x2C the row's flag, integer > 0 (5th argument)
    int      nTransition;     // +0x30 TRANSITION_* (the row's value; above 2 read as 0)
};

C_ASSERT(sizeof(LString) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SStructureStageEffect, strEffectName) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(SStructureStageEffect, dwParam28) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(SStructureStageEffect, dwParam2C) == (sizeof(void*) == 8 ? 52 : 0x2C));
C_ASSERT(offsetof(SStructureStageEffect, nTransition) == (sizeof(void*) == 8 ? 56 : 0x30));
C_ASSERT(sizeof(SStructureStageEffect) == (sizeof(void*) == 8 ? 64 : 0x34));
