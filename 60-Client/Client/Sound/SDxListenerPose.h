#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>   // D3DXVECTOR3

// SDxListenerPose (0x30): the cached listener basis held by CDxSound at +0xB0. No RTTI; names ours.
// DxSound.cpp. The constructor (0xBF7A40) sets the three direction vectors; vPos is written
// only by SetListenerTransform (not initialised by the constructor).
struct SDxListenerPose
{
    // 0xBF7A40: the default basis; vPos is left unset.
    SDxListenerPose() : vFront(0.0f, 0.0f, 1.0f), vUp(0.0f, 1.0f, 0.0f), vRight(-1.0f, 0.0f, 0.0f) {}

    D3DXVECTOR3 vPos;     // +0x00 listener position
    D3DXVECTOR3 vFront;   // +0x0C forward (default 0,0,1)
    D3DXVECTOR3 vUp;      // +0x18 up      (default 0,1,0)
    D3DXVECTOR3 vRight;   // +0x24 right   (default -1,0,0; recomputed as normalize(front x up))
};

C_ASSERT(sizeof(SDxListenerPose) == 0x30);
C_ASSERT(offsetof(SDxListenerPose, vFront) == 0x0C);
C_ASSERT(offsetof(SDxListenerPose, vUp)    == 0x18);
C_ASSERT(offsetof(SDxListenerPose, vRight) == 0x24);
