#pragma once

// SWorldSlotArray: the horizon buffer of SWorld (+0x235A; no RTTI, the name is ours): per screen column
// the screen y of the highest terrain edge drawn so far this frame. Reset (0x9EFB60,
// SWorld::OnDeviceRestored with the back-buffer width / height) re-allocates it zeroed; SWorld::Draw
// zeroes it after every frame. SWorld::CollectVisibleWorldBlocks draws the bottom edges of the blocks
// into it, nearest first (AccumulateClippedHorizonSegment), and tests the top edges of the farther ones
// against it (TestClippedHorizonSegment).

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR4

struct SWorldSlotArray
{
    // 0x9EFB60: nNewWidth columns (operator new, the old array freed), all 0; the height kept for the
    // raster's top clamp.
    void Reset(int nNewWidth, int nNewHeight);

    // 0xA41E20 (free in the index, the array in the first argument): the clip-space segment vFrom ..
    // vTo clipped to the near plane (z > 0) and mapped to the fWidth x fHeight viewport; TRUE when it
    // is behind the near plane or below the horizon in every column it covers.
    BOOL TestClippedHorizonSegment(D3DXVECTOR4 vFrom, D3DXVECTOR4 vTo, float fWidth, float fHeight);
    // 0xA41DA0 (free in the index): the same segment raised into the horizon.
    void AccumulateClippedHorizonSegment(D3DXVECTOR4 vFrom, D3DXVECTOR4 vTo, float fWidth, float fHeight);
    // 0xA41820: the screen segment (fX0, fY0) .. (fX1, fY1) is below the horizon in every column it
    // covers (also off the buffer): 1, else 0.
    int  TestSegmentOccluded(float fX0, float fY0, float fX1, float fY1);
    // 0xA419A0: the horizon raised to the screen segment in the columns it covers (a y at or beyond the
    // height becomes 1e38: the column is closed).
    void RasterizeSegment(float fX0, float fY0, float fX1, float fY1);

    int     nWidth;     // +0x00 columns
    int     nHeight;    // +0x04 the viewport height
    float*  pfHorizon;  // +0x08 nWidth columns
};

C_ASSERT(sizeof(SWorldSlotArray) == (sizeof(void*) == 8 ? 16 : 12));
