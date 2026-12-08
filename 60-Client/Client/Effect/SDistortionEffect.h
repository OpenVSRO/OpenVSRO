#pragma once

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

// SDistortionEffect - one active distortion ripple held in CScreenDistortion::m_listEffects (payload
// 0x28, list node 0x30). type 1 is screen-space (nScreenX/Y), type 2 is world-space (vWorldPos). Only
// the fields for the effect's own type are meaningful; the other type's fields are left uninitialised
// by the add methods (copied as harmless garbage - matches the original).
struct SDistortionEffect
{
    DWORD       dwType;      // +0x00  1 = screen-space, 2 = world-space
    int         nScreenX;    // +0x04  type 1 centre x (px)
    int         nScreenY;    // +0x08  type 1 centre y (px)
    D3DXVECTOR3 vWorldPos;   // +0x0C  type 2 world position
    float       fRadius;     // +0x18  radius (px for type 1, world units for type 2)
    DWORD       dwDuration;  // +0x1C  ramp-in time
    float       fStrength;   // +0x20  stored as (scale - 1.0f)
    DWORD       dwElapsed;   // +0x24  accumulated time (starts 0)

    // 0xBC6C10 default ctor: elapsed 0, type 2. Other fields are intentionally left uninitialised.
    SDistortionEffect() : dwType(2), dwElapsed(0) {}
};

C_ASSERT(sizeof(SDistortionEffect) == 0x28);
C_ASSERT(offsetof(SDistortionEffect, vWorldPos) == 0x0C);
C_ASSERT(offsetof(SDistortionEffect, dwElapsed) == 0x24);
