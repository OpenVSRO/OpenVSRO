#pragma once
#include <windows.h>
#include <stddef.h>                    // offsetof
#include "BSLib/PoolStl.h"            // LList<T>::Type (the real pooled std::list, 0xC control block)
#include "EngineCommon/EngineMath.h"  // Vector3
#include "CatmullRomSpline.h"         // CatmullRomVec3 (the default interpolator)

// SSplinePath -- provisional name (no RTTI, no vftable). A Catmull-Rom spline path: an ordered list of
// float4 knots plus an interpolator, a cached list cursor and a small result buffer. sizeof 0x44,
// ctor 0xA58050. SHARED: embedded by CNavigatedObject (+0x30) and by other owners (sub_C2C970,
// sub_C328A0, ...; CCompoundObj's afterimage trails embed two). It
// lives in its own header so later owners include it instead of copying the struct.
//
// The method bodies ported here (ctor / AddPoint 0xA587D0 / GetPoint 0xA586D0 / Evaluate 0xA58890) are
// the copies at 0xA58xxx that the CNavigatedObject code calls. Other owners have their own copies.

// One spline knot (0x10): a point plus a per-knot flag. List node = 0x18 (pool alloc).
struct SSplinePathPoint
{
    float x, y, z;   // +0x00
    DWORD flag;      // +0x0C
};
C_ASSERT(sizeof(SSplinePathPoint) == 0x10);

// vec3 interpolator: out = f(self, t, p0..p3), t in [0,1]; writes xyz only and returns out. The first
// arg (the owning path) is unused by the default. Same signature as CCameraWorking.h so the two agree
// if ever included in one translation unit.
typedef float* (__cdecl* PFN_SplineInterp)(void* pSelf, float t, float* pOut,
                                           float* p0, float* p1, float* p2, float* p3);
// optional pre-pass over the 4 control points before interpolation (e.g. angle unwrap); 0 = none.
typedef void   (__cdecl* PFN_SplinePrepare)(float* p0, float* p1, float* p2, float* p3);

struct SSplinePath
{
    // 0xA58050 (inlined into each owner's ctor): empty knot list; interp defaults to the Catmull-Rom
    // sampler when the arg is null; maxPoints 0 = unbounded.
    SSplinePath(PFN_SplineInterp interp = 0, int maxPoints = 0);

    // 0xA587D0: append a knot {p, flag}; invalidate the cursor; if maxPoints>0, drop front knots until
    // the count is within maxPoints.
    void AddPoint(const Vector3& p, int flag = 0);

    // 0xA586D0: the knot at index (the original resumes from a cached list node; see the .cpp).
    SSplinePathPoint* GetPoint(int index);

    // 0xA58890: sample at (t, seg). seg<0 -> first knot; seg>=count-1 -> last knot; else the 4 control
    // knots are seg-1 (=>0 at seg 0), seg, seg+1, seg+2 (clamped to last). Runs preXform on copies of
    // the control points first when set, then interp into out[]; returns out.
    float* Evaluate(float t, int seg);

    // 0xC2AB60 (the CCompoundObj afterimage copy): drop the knot at index (0 when there is none);
    // the cursor is invalidated.
    int ErasePoint(int index);

    float             f0;          // +0x00  ctor -1.0f (flt_E1B878); never read
    float             f4;          // +0x04  0; never read
    float             f8;          // +0x08  0; never read
    PFN_SplinePrepare preXform;    // +0x0C  0, or a pre-pass over the control points
    PFN_SplineInterp  interp;      // +0x10  default CatmullRomVec3 (0x4E0920)
    void*             cacheProxy;  // +0x14  cached-cursor owner (= &points); ctor 0
    void*             cacheNode;   // +0x18  cached list node hint; ctor 0
    int               maxPoints;   // +0x1C  0 = unbounded; AddPoint drops the front past this
    int               pointCount;  // +0x20  mirrors points.size()
    LList<SSplinePathPoint>::Type points;  // +0x24  12-byte control block (+0x24..+0x2F)
    int               cacheIndex;  // +0x30  index of cacheNode, -1 = invalid
    float             out[4];      // +0x34  Evaluate result buffer
};

C_ASSERT(offsetof(SSplinePath, preXform) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(SSplinePath, interp) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(SSplinePath, cacheProxy) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SSplinePath, cacheNode) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(offsetof(SSplinePath, maxPoints) == (sizeof(void*) == 8 ? 48 : 0x1C));
C_ASSERT(offsetof(SSplinePath, pointCount) == (sizeof(void*) == 8 ? 52 : 0x20));
C_ASSERT(offsetof(SSplinePath, points) == (sizeof(void*) == 8 ? 56 : 0x24));
C_ASSERT(offsetof(SSplinePath, cacheIndex) == (sizeof(void*) == 8 ? 72 : 0x30));
C_ASSERT(offsetof(SSplinePath, out) == (sizeof(void*) == 8 ? 76 : 0x34));
C_ASSERT(sizeof(SSplinePath) == (sizeof(void*) == 8 ? 96 : 0x44));
