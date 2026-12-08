#pragma once

// SSkyTriangle: one triangle of SAtmosphere's sky geometry (no RTTI, the name is ours): three WORD
// vertex indices, 6 bytes; the index buffers take the vectors as they are (CreateGfxBuffers).

#include <windows.h>

#pragma pack(push, 1)

struct SSkyTriangle
{
    WORD    awVertex[3];    // +0x00
};

#pragma pack(pop)

C_ASSERT(sizeof(SSkyTriangle) == 6);
