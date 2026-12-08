#pragma once

#include <windows.h>
#include <stddef.h>

// SEFStaticEmit (RTTI .?AUSEFStaticEmit@@ through SEEParameter<SEFStaticEmit>; 20 bytes). The
// settings of a "StaticEmit" source (the static emitter of an effect node): four integers and a
// float, read and written as one block. Defaults (CEFCStaticEmit) {0, 1, 1, 1, 1.0f}.
struct SEFStaticEmit
{
    int     nStartFrame;    // +00 first frame of the emission (frame of the source element)
    int     nDuration;      // +04 frames the emission lasts
    int     nInterval;      // +08 frames between two emissions (<= 0: none)
    int     nMaxCount;      // +0C elements a group emits at most
    float   fCountPerEmit;  // +10 elements per emission (fractions accumulate)
};

C_ASSERT(sizeof(SEFStaticEmit) == 0x14);
