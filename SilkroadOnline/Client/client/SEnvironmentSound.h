#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString

class IPrimSound;

// SEnvironmentSound: one ambient sound of an area (a "<3>" line of textdata\effectenvsnd.txt: "file"
// min~max; 0x2C bytes, held by value in SEnvironmentSoundSet). No RTTI; name ours. nMinInterval 0 is a
// looping sound started when the area is entered; otherwise the sound replays every nMinInterval ..
// nMaxInterval - 1 sound-timer ticks (2 seconds; the countdown is lowered by 2 per tick).
struct SEnvironmentSound
{
    int             nMinInterval;   // +0x00 0: looping
    int             nMaxInterval;   // +0x04
    int             nCountdown;     // +0x08 not set by the loader (the stack entry's leftover)
    LString         strFile;        // +0x0C lower case, under "prim\snd\env\"
    IPrimSound*     pSound;         // +0x28 created by SelectEnvironmentSoundSet (not set by the loader)
};
C_ASSERT(offsetof(SEnvironmentSound, strFile) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(SEnvironmentSound, pSound) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(sizeof(SEnvironmentSound) == (sizeof(void*) == 8 ? 56 : 0x2C));
