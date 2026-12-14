#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3d9.h>            // IDirect3DTexture9
#include "BSLib/PoolStl.h"   // LList
#include "STexEmptyBlock.h"

// STexData (objengine\TextureMgr.cpp; the name follows the assert "pTexData"): one texture page of the
// texture page manager CTextureMgr, an A1R5G5B5 texture nWidth x 512 cut into horizontal strips. The
// free rows are kept as a sorted list of runs (Empties); an empty list with no user means the whole page
// is free. Items of the pool g_texDataPool ("S00077", 0x011131A0). No RTTI, no vtable.
struct STexData
{
    // 0xBC3750 (the pool's New, index CreatePage): no texture, no user, an empty run list.
    STexData();
    // 0xBC33C0: the texture, then the run list.
    ~STexData();

    // 0xBC2260: release the page texture.
    void ReleaseTexture();
    // 0xBC3FD0: take nRows rows (first fit) and return their first row; -1 when no run fits.
    int AllocRegion(int nRows);
    // 0xBC4150: give back nRows rows at nOffset, merged with the neighbouring free runs.
    void FreeRegion(int nOffset, int nRows);
    // 0xBC2DC0: nMaxEmpty = the longest free run.
    void UpdateMaxEmpty();

    IDirect3DTexture9*             pTexture;    // +0x00
    int                            nUseCount;   // +0x04 the strips handed out
    int                            nMaxEmpty;   // +0x08 the longest free run (rows)
    LList<STexEmptyBlock>::Type    Empties;     // +0x0C the free runs, by row
    DWORD                          nWidth;      // +0x18 the page width (a power of two; the map key)
    int                            nHeight;     // +0x1C 512
};
C_ASSERT(sizeof(STexData) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(STexData, nMaxEmpty) == (sizeof(void*) == 8 ? 12 : 0x08));
C_ASSERT(offsetof(STexData, Empties) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(STexData, nWidth) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(offsetof(STexData, nHeight) == (sizeof(void*) == 8 ? 36 : 0x1C));
