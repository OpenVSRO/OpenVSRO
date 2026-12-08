#include "SSplinePath.h"

// 0xA58050 (inlined into each owner's ctor). The knot list default-constructs (empty); the result
// buffer is scratch, written by Evaluate before it is read (zeroed here for cleanliness).
SSplinePath::SSplinePath(PFN_SplineInterp pInterp, int nMaxPoints)
    : f0(-1.0f),
      f4(0.0f),
      f8(0.0f),
      preXform(0),
      interp(pInterp ? pInterp : CatmullRomVec3),   // default Catmull-Rom when none supplied
      cacheProxy(0),
      cacheNode(0),
      maxPoints(nMaxPoints),
      pointCount(0),
      cacheIndex(-1)
{
    out[0] = out[1] = out[2] = out[3] = 0.0f;
}

// 0xA587D0
void SSplinePath::AddPoint(const Vector3& p, int flag)
{
    SSplinePathPoint knot;
    knot.x = p.x;
    knot.y = p.y;
    knot.z = p.z;
    knot.flag = (DWORD)flag;
    points.push_back(knot);
    ++pointCount;
    cacheIndex = -1;                 // cursor invalidated
    if (maxPoints > 0)
        while (pointCount > maxPoints)
        {
            points.pop_front();      // bounded path: keep only the newest maxPoints knots
            --pointCount;
        }
}

// 0xA586D0. The original resumes a cached list node from cacheIndex when the request is at/after it,
// else walks from the head. We re-derive the iterator by advancing from begin (the same knot) and
// refresh the cursor fields; the knot lives in a stable list node, so the returned pointer stays valid
// across further GetPoint calls (Evaluate relies on that).
SSplinePathPoint* SSplinePath::GetPoint(int index)
{
    if (index < 0)
        index = 0;
    LList<SSplinePathPoint>::Type::iterator it = points.begin();
    for (int i = 0; i < index && it != points.end(); ++i)
        ++it;
    cacheProxy = &points;
    cacheIndex = index;
    cacheNode  = (it != points.end()) ? &*it : 0;
    return (it != points.end()) ? &*it : 0;
}

// 0xA58890
float* SSplinePath::Evaluate(float t, int seg)
{
    const int n = pointCount;
    if (n <= 0)                      // defensive: empty path (the original assumes knots present)
        return out;

    if (seg < 0)                     // before the first segment -> clamp to the first knot
    {
        SSplinePathPoint* k = GetPoint(0);
        out[0] = k->x; out[1] = k->y; out[2] = k->z;
        return out;
    }
    if (seg >= n - 1)                // at/after the last segment -> clamp to the last knot
    {
        SSplinePathPoint* k = GetPoint(n - 1);
        out[0] = k->x; out[1] = k->y; out[2] = k->z;
        return out;
    }

    // 4 control knots: seg-1 (0 at seg 0), seg, seg+1, seg+2 (clamped to the last knot).
    const int i0 = (seg > 0) ? seg - 1 : 0;
    const int i1 = seg;
    const int i2 = seg + 1;
    const int i3 = (seg + 2 <= n - 1) ? seg + 2 : n - 1;
    float* p0 = (float*)GetPoint(i0);   // &knot.x; the knot starts with x,y,z
    float* p1 = (float*)GetPoint(i1);
    float* p2 = (float*)GetPoint(i2);
    float* p3 = (float*)GetPoint(i3);

    if (preXform)
    {
        float c0[3] = { p0[0], p0[1], p0[2] };
        float c1[3] = { p1[0], p1[1], p1[2] };
        float c2[3] = { p2[0], p2[1], p2[2] };
        float c3[3] = { p3[0], p3[1], p3[2] };
        preXform(c0, c1, c2, c3);
        return interp(this, t, out, c0, c1, c2, c3);
    }
    return interp(this, t, out, p0, p1, p2, p3);
}

// 0xC2AB60
int SSplinePath::ErasePoint(int index)
{
    LList<SSplinePathPoint>::Type::iterator it = points.begin();
    for (int i = 0; i != index; ++i)
    {
        if (it == points.end())
            return 0;
        ++it;
    }
    if (it == points.end())
        return 0;
    points.erase(it);
    --pointCount;
    cacheIndex = -1;                 // cursor invalidated
    return 1;
}
