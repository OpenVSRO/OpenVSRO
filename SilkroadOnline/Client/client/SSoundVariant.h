#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString

// SSoundVariant: one sound file of an effect sound (a line of textdata\effectsound.txt; operator
// new(0x24) by CGEffSoundBody::LoadSoundTables, deleted by ClearSoundTables). No RTTI; name ours.
// PlayCueByName picks one variant of the cue at random; a variant plays every (wInterval + 1)-th time
// it is picked.
struct SSoundVariant
{
    WORD        wInterval;      // +0x00 picks skipped between two plays (the countdown restarts here)
    WORD        wCountdown;     // +0x02 0 when loaded; counts down per pick, plays below 0
    float       fVolume;        // +0x04 0..1 (the file's 0..100 clamped)
    LString     strPath;        // +0x08 "prim\snd\<folder><file>", lower case (the cache key)
};
C_ASSERT(offsetof(SSoundVariant, fVolume) == 0x04);
C_ASSERT(offsetof(SSoundVariant, strPath) == 0x08);
C_ASSERT(sizeof(SSoundVariant) == (sizeof(void*) == 8 ? 40 : 0x24));
