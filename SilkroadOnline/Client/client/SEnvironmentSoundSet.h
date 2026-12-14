#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LVector / LString
#include "SEnvironmentSound.h"

// SEnvironmentSoundSet: the music and the ambient sounds of one area ("<1>" block of
// textdata\effectenvsnd.txt; operator new(0x40), the mapped value of
// CGEffSoundBody::s_environmentSets). No RTTI; name ours. The ambient sounds come in two variants,
// "<2>" day (0) and night (1) (the Korean words of the file); CGEffSoundBody::SetEnvironmentVariant
// picks the one SelectEnvironmentSoundSet uses.
struct SEnvironmentSoundSet
{
    enum { VARIANT_COUNT = 2 };

    LVector<SEnvironmentSound>::Type    variants[VARIANT_COUNT];   // +0x00 day / night
    LString                             strMusic;                  // +0x20 lower-case music file of the area
    int                                 nMusicRepeat;              // +0x3C repeats after the first play (-1: forever, the file's 0)
};
C_ASSERT(offsetof(SEnvironmentSoundSet, strMusic) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(offsetof(SEnvironmentSoundSet, nMusicRepeat) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(sizeof(SEnvironmentSoundSet) == (sizeof(void*) == 8 ? 88 : 0x40));
