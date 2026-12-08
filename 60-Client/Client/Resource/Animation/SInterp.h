#pragma once

#include <windows.h>     // DWORD, BOOL, C_ASSERT
#include <stddef.h>      // offsetof
#include <d3dx9math.h>   // D3DXVECTOR2, D3DXVECTOR3

// SInterp<T>: a linear blend of a value towards a target over a fixed duration (no RTTI, no vtable;
// name ours). The binary has one out-of-line copy per value type with the same field order
// {current, start, target, delta, done, t, duration, 1/duration}, which is a template instantiated
// for float (0x20 bytes), D3DXVECTOR2 (0x30) and D3DXVECTOR3 (0x40):
//   float       (FR19 "float interpolator"): Step 0x9C7BC0, Reset 0x9C9670, SetTarget 0x9C7B90
//   D3DXVECTOR2 (CICharactor +0x328, scale):  Step 0x9C8C40, Reset 0x9C8E50
//   D3DXVECTOR3 (CICharactor +0x2E8, normal): Step 0x9C8B30, Reset 0x9C96C0, SetTarget 0x9C8AC0
//   D3DXVECTOR4 (CGWeatherManager +0x74, the r, g, b, a screen colour fade; 0x50 bytes): Step 0xA423A0, SetDuration
//   0xA41F00, SetTarget 0xA42280 / 0xA42310, Reset(v, d) 0xA42F40
// CICharactor keeps one of each kind, plus three float blends for the point-light fade and one for
// the animation speed; CIGIDObject keeps a float blend at +0x22C.
template <class T>
struct SInterp
{
    // Snap to vValue: current = start = target = vValue, no delta, finished (t = 1). The float and
    // D3DXVECTOR3 copies also set the duration (Reset(v, d)); the D3DXVECTOR2 copy keeps it.
    void Reset(const T& vValue)
    {
        vCurrent = vValue;
        bDone    = 0;
        vTarget  = vValue;
        fT       = 0.0f;
        vStart   = vCurrent;
        vDelta   = vTarget - vStart;
        fT       = 1.0f;
        bDone    = 1;
    }
    void Reset(const T& vValue, float fSeconds)
    {
        SetDuration(fSeconds);
        Reset(vValue);
    }

    // The blend time; below a millisecond the blend is instant (duration 0, rate 1).
    void SetDuration(float fSeconds)
    {
        if (fSeconds >= 0.001f)
        {
            fDuration = fSeconds;
            fRate     = 1.0f / fSeconds;
        }
        else
        {
            fDuration = 0.0f;
            fRate     = 1.0f;
        }
    }

    // Start a blend from the current value to vValue (t = 0, running).
    void SetTarget(const T& vValue)
    {
        bDone   = 0;
        vTarget = vValue;
        fT      = 0.0f;
        vStart  = vCurrent;
        vDelta  = vTarget - vStart;
    }

    // Advance the blend by fElapsed seconds. 0 when it had already finished, else 1 (also on the
    // step that reaches the target, which snaps to it and marks it finished).
    BOOL Step(float fElapsed)
    {
        if (bDone)
            return FALSE;
        fT = fRate * fElapsed + fT;
        if (fT < 1.0f)
        {
            vCurrent = vStart + vDelta * fT;
        }
        else
        {
            fT       = 1.0f;
            vCurrent = vTarget;
            bDone    = 1;
        }
        return TRUE;
    }

    T     vCurrent;    // +0x00
    T     vStart;      // +1 * sizeof(T)
    T     vTarget;     // +2 * sizeof(T)
    T     vDelta;      // +3 * sizeof(T)  target - start
    DWORD bDone;       // +4 * sizeof(T)  1 once the target is reached
    float fT;          // blend position 0 .. 1
    float fDuration;   // seconds
    float fRate;       // 1 / fDuration (1 for an instant blend)
};

typedef SInterp<float>       SInterpFloat;
typedef SInterp<D3DXVECTOR2> SInterpVec2;
typedef SInterp<D3DXVECTOR3> SInterpVec3;
typedef SInterp<D3DXVECTOR4> SInterpVec4;

C_ASSERT(sizeof(SInterpFloat) == 0x20);
C_ASSERT(sizeof(SInterpVec2)  == 0x30);
C_ASSERT(sizeof(SInterpVec3)  == 0x40);
C_ASSERT(offsetof(SInterpFloat, bDone) == 0x10);
C_ASSERT(offsetof(SInterpFloat, fRate) == 0x1C);
C_ASSERT(offsetof(SInterpVec2, bDone)  == 0x20);
C_ASSERT(offsetof(SInterpVec2, fDuration) == 0x28);
C_ASSERT(offsetof(SInterpVec3, vDelta) == 0x24);
C_ASSERT(offsetof(SInterpVec3, bDone)  == 0x30);
C_ASSERT(offsetof(SInterpVec3, fDuration) == 0x38);
C_ASSERT(sizeof(SInterpVec4)  == 0x50);
C_ASSERT(offsetof(SInterpVec4, bDone)  == 0x40);
C_ASSERT(offsetof(SInterpVec4, fRate)  == 0x4C);
