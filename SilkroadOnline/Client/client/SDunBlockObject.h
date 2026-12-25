#pragma once

#include <windows.h>    // DWORD, C_ASSERT
#include <stddef.h>     // offsetof
#include <d3dx9math.h>  // D3DXVECTOR3
#include "BSLib/PoolStl.h"  // LString

class CCompoundObj;

// SDunBlockObject: one placed object of a dungeon block (CRTDunBlock::m_Objects, 116-byte elements,
// "objdata" in the original asserts). Read by CRTDunBlock::Load; its model is created by
// LoadDungeonObject (0xC6BE00). The compiler-generated copy / destroy are 0xC6B560 / 0xC6B2F0.
struct SDunBlockObject
{
    enum
    {
        FLAG_DYNAMIC = 0x02,    // listed in CRTDunBlock::m_DynamicObjects; its model follows the block's motion
        FLAG_WATER   = 0x04,    // a water quad: not drawn, its outline goes to the water vertices
    };

    SDunBlockObject()
        : dwFlags(0), fRadiusSq(0.0f), dwField64(0), nLightIndex(0), pObject(NULL), nWaterColor(0)
    {
        vPosition = vRotation = vScale = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    }

    LString         strName;        // +0x00
    LString         strPath;        // +0x1C the resource (.bsr) or compound (.cpd) file
    DWORD           dwFlags;        // +0x38 FLAG_*
    D3DXVECTOR3     vPosition;      // +0x3C in the block
    D3DXVECTOR3     vRotation;      // +0x48 Euler angles (x, y, z)
    D3DXVECTOR3     vScale;         // +0x54
    float           fRadiusSq;      // +0x60 dynamic objects: the squared horizontal half extent of the model
    DWORD           dwField64;      // +0x64 (copied only)
    int             nLightIndex;    // +0x68 the block light the model is lit by (CRTDunBlock::GetLight)
    CCompoundObj*   pObject;        // +0x6C the model
    int             nWaterColor;    // +0x70 water only: its colour (0xFFRRGGBB)
};
C_ASSERT(offsetof(SDunBlockObject, strPath)     == 0x1C);
C_ASSERT(offsetof(SDunBlockObject, dwFlags)     == 0x38);
C_ASSERT(offsetof(SDunBlockObject, vPosition)   == 0x3C);
C_ASSERT(offsetof(SDunBlockObject, vScale)      == 0x54);
C_ASSERT(offsetof(SDunBlockObject, fRadiusSq)   == 0x60);
C_ASSERT(offsetof(SDunBlockObject, nLightIndex) == 0x68);
C_ASSERT(offsetof(SDunBlockObject, pObject)     == 0x6C);
C_ASSERT(offsetof(SDunBlockObject, nWaterColor) == 0x70);
C_ASSERT(sizeof(SDunBlockObject) == 0x74);
