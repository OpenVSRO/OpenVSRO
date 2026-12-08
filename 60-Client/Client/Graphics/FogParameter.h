#pragma once

#include <windows.h>    // BYTE, DWORD, C_ASSERT
#include <stddef.h>     // offsetof
#include <d3d9.h>       // D3DCOLOR

// FogParameter: the fog of a dungeon block (CRTDunBlock +0x70, from the pool CMemPool<"S00044",
// FogParameter, 100, 1>; CRTDunBlock::GetFogParameters, slot 5) and the fog a CCompoundObj takes as its
// empty-type source (SWorld::DrawDungeonWorld fills a stack copy for the world's dungeon model). The
// constructor 0xBBD9D0 clears only bEnable; the defaults of a new block are colour 0xFFA7A7A7, near
// -200, far 1000, density 0.002.
struct FogParameter
{
    FogParameter() : bEnable(0) {}

    D3DCOLOR    dwColor;        // +0x00
    float       fNear;          // +0x04 the fog start
    float       fFar;           // +0x08 the fog end
    float       fDensity;       // +0x0C
    BYTE        bEnable;        // +0x10 the four values below are read (CRTDunBlock::Load)
    BYTE        abPad11[3];     // +0x11
    float       afExtra[4];     // +0x14
};
C_ASSERT(offsetof(FogParameter, fDensity) == 0x0C);
C_ASSERT(offsetof(FogParameter, bEnable)  == 0x10);
C_ASSERT(offsetof(FogParameter, afExtra)  == 0x14);
C_ASSERT(sizeof(FogParameter) == 0x24);
