#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include <d3dx9math.h>            // D3DXVECTOR3

// SScriptSpawnArea (no RTTI; name ours): one circle of the random crowd of an intro script
// (CGScript::SpawnEuropeIntroObjects 0x51DEA0 / SpawnChinaJanganObjects 0x51DBA0 build a table of them
// on the stack; CGScript::SpawnRandomObjects 0x518920 places the characters and walks them around in
// it). 20 bytes.
struct SScriptSpawnArea
{
    WORD        wRegionId;      // +0x00 the region of the centre
    WORD        wPad02;         // +0x02 (not set by the original)
    D3DXVECTOR3 vCenter;        // +0x04 the centre in the region
    float       fRadius;        // +0x10 the radius (truncated to whole units by the spawner)
};

C_ASSERT(offsetof(SScriptSpawnArea, vCenter) == 0x04);
C_ASSERT(offsetof(SScriptSpawnArea, fRadius) == 0x10);
C_ASSERT(sizeof(SScriptSpawnArea) == 0x14);
