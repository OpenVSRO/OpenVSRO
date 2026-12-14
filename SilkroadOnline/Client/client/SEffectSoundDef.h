#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"   // LVector
#include "SSoundVariant.h"

// SEffectSoundDef: the variants of one effect sound cue (the mapped value of
// CGEffSoundBody::m_effectSoundDefs, keyed "<category>:<name>:<...>" from effectsound.txt; operator
// new(0x10) by AddEffectSoundDefinition, deleted by ClearSoundTables with its variants). No RTTI;
// name ours.
struct SEffectSoundDef
{
    LVector<SSoundVariant*>::Type   variants;   // +0x00 owned
};
C_ASSERT(sizeof(SEffectSoundDef) == (sizeof(void*) == 8 ? 24 : 0x10));
