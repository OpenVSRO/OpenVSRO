#pragma once

#include <d3d9.h>      // D3DMATRIX
#include <stddef.h>    // offsetof

// STransformCache: the 0xC0-byte block CRStateMgr takes from its 192-byte pool (+0xA24): the copies of
// the world / view / projection transforms last given to the device (the dead SetTransform 0x4DFEF0
// stores D3DTS_WORLD at +0x00, D3DTS_VIEW at +0x40, D3DTS_PROJECTION at +0x80; CObjRenderer and the
// shadow passes write the view / projection copies directly). No RTTI, name ours.
struct STransformCache
{
    D3DMATRIX matWorld;        // +0x00
    D3DMATRIX matView;         // +0x40
    D3DMATRIX matProjection;   // +0x80
};
C_ASSERT(sizeof(STransformCache) == 0xC0);
C_ASSERT(offsetof(STransformCache, matView)       == 0x40);
C_ASSERT(offsetof(STransformCache, matProjection) == 0x80);
