#pragma once
#include <windows.h>
#include <stddef.h>                    // offsetof
#include "EngineCommon/EngineMath.h"  // Vector3
#include "SSplinePath.h"              // embedded path (+0x30), shared header

// CNavigatedObject (RTTI .?AVCNavigatedObject@@, no base; vftable 0xDE5B34 with a single slot = the
// scalar-deleting dtor; sizeof 0x88) -- a mover that follows a Catmull-Rom spline toward a target at a
// speed, regenerating a random wander spline when it runs out. No nav-mesh member.
//
// dead in original (no construct site / 0 callers) -- ported for coverage.
class CNavigatedObject
{
public:
    CNavigatedObject();              // 0xA580C0
    // body 0xA57FC0; the scalar-deleting dtor 0xA58010 (vftable slot 0) is compiler-generated.
    virtual ~CNavigatedObject();

    void ResetNavigation();          // 0xA57EB0

    // 0xA58A30: seed a 4-knot path start -> via -> target -> (extrapolated end) and the segment state.
    void SetupPath(const Vector3& start, const Vector3& via, const Vector3& target,
                   float speed, float range, DWORD flags);

    // 0xA58BF0: replace the path with a fresh random wander around curPos toward targetPos.
    void GenerateWanderPath();

    // 0xA58EE0: re-anchor to a new target, advance along the spline by dtMs, write out position and
    // delta; returns how many times a segment boundary counted as "arrived" this step.
    int  Update(int dtMs, const Vector3& newTarget, Vector3* outPos, Vector3* outDelta);

public:
    // vptr occupies +0x00 (supplied by the virtual dtor).
    Vector3     prevPos;       // +0x04  position before the last Update
    Vector3     curPos;        // +0x10  current position
    Vector3     targetPos;     // +0x1C  target position
    float       speed;         // +0x28  reset 1.0; units*10 per second along the spline
    float       range;         // +0x2C  reset 10.0 (flt_D81A88); wander radius / end-knot extension
    SSplinePath path;          // +0x30  0x44 bytes
    int         segIndex;      // +0x74  current spline segment
    float       segT;          // +0x78  0..1 progress within the segment
    int         lastSegIndex;  // +0x7C  segment index counted as "arrived"
    float       segLength;     // +0x80  length of the current segment (speed divisor)
    DWORD       flags;         // +0x84  bit0: wander offset pulled toward target; bit1: Y upward-only
};

C_ASSERT(offsetof(CNavigatedObject, prevPos) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CNavigatedObject, curPos) == (sizeof(void*) == 8 ? 20 : 0x10));
C_ASSERT(offsetof(CNavigatedObject, targetPos) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(CNavigatedObject, speed) == (sizeof(void*) == 8 ? 44 : 0x28));
C_ASSERT(offsetof(CNavigatedObject, range) == (sizeof(void*) == 8 ? 48 : 0x2C));
C_ASSERT(offsetof(CNavigatedObject, path) == (sizeof(void*) == 8 ? 56 : 0x30));
C_ASSERT(offsetof(CNavigatedObject, segIndex) == (sizeof(void*) == 8 ? 152 : 0x74));
C_ASSERT(offsetof(CNavigatedObject, segT) == (sizeof(void*) == 8 ? 156 : 0x78));
C_ASSERT(offsetof(CNavigatedObject, lastSegIndex) == (sizeof(void*) == 8 ? 160 : 0x7C));
C_ASSERT(offsetof(CNavigatedObject, segLength) == (sizeof(void*) == 8 ? 164 : 0x80));
C_ASSERT(offsetof(CNavigatedObject, flags) == (sizeof(void*) == 8 ? 168 : 0x84));
C_ASSERT(sizeof(CNavigatedObject) == (sizeof(void*) == 8 ? 176 : 0x88));
