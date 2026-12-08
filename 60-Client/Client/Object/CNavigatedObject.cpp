#include "CNavigatedObject.h"
#include "BSLib/PoolStl.h"   // LVector<Vector3>::Type (the temp knot buffer in Update)
#include <math.h>            // sqrtf (the __CIsqrt in the original)
#include <stdlib.h>          // rand

// component-wise a - b (the original inlines the subtraction).
static Vector3 vsub(const Vector3& a, const Vector3& b)
{
    Vector3 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    return r;
}

// one uniform sample in [0,1): rand() / 32767.0 exactly as the original divides.
static float rand01()
{
    return (float)rand() / 32767.0f;
}

// 0xA580C0. The embedded SSplinePath ctor (0xA58050) is inlined with interp=NULL, maxPoints=0; here the
// path member default-constructs to that, then ResetNavigation() clears the mover state.
CNavigatedObject::CNavigatedObject()
{
    ResetNavigation();
}

// body 0xA57FC0. The path member (and its pooled knot list) tears down via its own dtor; nothing else
// to release. The scalar-deleting dtor 0xA58010 (vtable slot 0) free()s the object and is generated.
CNavigatedObject::~CNavigatedObject()
{
}

// 0xA57EB0. Does not touch path.out / f0..f8 / preXform / interp / maxPoints / cache pointers
// (quirk 8: stale cursor/result left in place).
void CNavigatedObject::ResetNavigation()
{
    prevPos.x = prevPos.y = prevPos.z = 0.0f;
    curPos = prevPos;
    targetPos = prevPos;
    speed = 1.0f;
    range = 10.0f;                 // flt_D81A88
    segIndex = 0;
    segT = 0.0f;
    lastSegIndex = -1;
    segLength = 0.0f;
    flags = 0;
    path.points.clear();
    path.cacheIndex = -1;
    path.pointCount = 0;
}

// 0xA58A30
void CNavigatedObject::SetupPath(const Vector3& start, const Vector3& via, const Vector3& target,
                                 float newSpeed, float newRange, DWORD newFlags)
{
    curPos = start;
    targetPos = target;
    speed = newSpeed;
    range = newRange;
    flags = newFlags;

    path.points.clear();
    path.cacheIndex = -1;
    path.pointCount = 0;

    path.AddPoint(start, 0);
    path.AddPoint(via, 0);
    path.AddPoint(targetPos, 0);

    // extrapolated end knot = target + normalize(target - start) * range.
    // quirk 3: the direction is normalised with no zero-length guard, so start==target yields a NaN/inf
    // knot (the original inlines the divide; Vector3::Normalize would instead clamp to zero).
    Vector3 dir = vsub(target, start);
    float dirLen = dir.Length();
    dir.x /= dirLen; dir.y /= dirLen; dir.z /= dirLen;
    Vector3 endKnot;
    endKnot.x = target.x + dir.x * range;
    endKnot.y = target.y + dir.y * range;
    endKnot.z = target.z + dir.z * range;
    path.AddPoint(endKnot, 0);

    segIndex = 0;
    lastSegIndex = 2;
    segLength = vsub(start, via).Length();   // |start - via|
    segT = 0.0f;
    prevPos = start;
}

// 0xA58BF0
void CNavigatedObject::GenerateWanderPath()
{
    path.points.clear();
    path.cacheIndex = -1;
    path.pointCount = 0;

    // quirk 4: targetPos is pushed before curPos as the first two knots; segIndex later starts at 1.
    path.AddPoint(targetPos, 0);
    path.AddPoint(curPos, 0);

    // random point around curPos: +-range on X/Z; Y upward-only when flags&2, else +-range.
    Vector3 wander;
    wander.x = curPos.x + 2.0f * (rand01() - 0.5f) * range;
    wander.z = curPos.z + 2.0f * (rand01() - 0.5f) * range;
    if (flags & 2)
        wander.y = curPos.y + rand01() * range * 0.5f;
    else
        wander.y = curPos.y + 2.0f * (rand01() - 0.5f) * range;
    path.AddPoint(wander, 0);

    segLength = vsub(curPos, wander).Length();

    path.AddPoint(targetPos, 0);

    Vector3 off;
    if (flags & 1)
    {
        // quirk 5: one random factor is reused for all three axes of the offset.
        float k = rand01() * 0.3f + 0.2f;
        off.x = (targetPos.x - wander.x) * k;
        off.y = (targetPos.y - wander.y) * k;
        off.z = (targetPos.z - wander.z) * k;
    }
    else
    {
        off.x = 2.0f * (rand01() - 0.5f) * range;
        off.z = 2.0f * (rand01() - 0.5f) * range;
        if (flags & 2)
            off.y = rand01() * range;
        else
            off.y = 2.0f * (rand01() - 0.5f) * range;
    }
    Vector3 endKnot;
    endKnot.x = targetPos.x + off.x;
    endKnot.y = targetPos.y + off.y;
    endKnot.z = targetPos.z + off.z;
    path.AddPoint(endKnot, 0);

    segIndex = 1;
    lastSegIndex = 3;
}

// 0xA58EE0
int CNavigatedObject::Update(int dtMs, const Vector3& newTarget, Vector3* outPos, Vector3* outDelta)
{
    if (dtMs < 0)
        dtMs = 0;

    Vector3 shift = vsub(newTarget, targetPos);
    targetPos = newTarget;
    prevPos = curPos;

    // quirk 7: rebuild the whole knot list every call, each knot shifted by the target delta.
    LVector<Vector3>::Type shifted;
    shifted.resize(path.pointCount);
    for (int i = 0; i < path.pointCount; ++i)
    {
        const float* e = path.Evaluate(0.0f, i);   // t=0 -> the segment's left knot (knot i)
        shifted[i].x = e[0] + shift.x;
        shifted[i].y = e[1] + shift.y;
        shifted[i].z = e[2] + shift.z;
    }
    path.points.clear();
    path.cacheIndex = -1;
    path.pointCount = 0;
    for (int i = 0; i < (int)shifted.size(); ++i)
        path.AddPoint(shifted[i], 0);

    const float* cur = path.Evaluate(segT, segIndex);
    curPos.x = cur[0]; curPos.y = cur[1]; curPos.z = cur[2];
    *outPos = curPos;
    outDelta->x = curPos.x - prevPos.x;
    outDelta->y = curPos.y - prevPos.y;
    outDelta->z = curPos.z - prevPos.z;

    int arrived = 0;
    if (dtMs)
    {
        float dt = 0.0f;
        if (segLength != 0.0f)         // quirk 9: a zero-length segment gives dt=0 and never advances
            dt = speed * 10.0f * ((float)dtMs / 1000.0f) / segLength;
        segT += dt;
        while (segT > 1.0f)
        {
            ++segIndex;
            segT -= 1.0f;
            if (segIndex == lastSegIndex)
                ++arrived;
            if (segIndex < path.pointCount - 1)
            {
                // |knot[segIndex] - knot[segIndex+1]|; copy the first result before the second
                // Evaluate overwrites the shared out buffer.
                const float* a = path.Evaluate(0.0f, segIndex);
                Vector3 pa; pa.x = a[0]; pa.y = a[1]; pa.z = a[2];
                const float* b = path.Evaluate(0.0f, segIndex + 1);
                Vector3 pb; pb.x = b[0]; pb.y = b[1]; pb.z = b[2];
                segLength = vsub(pa, pb).Length();
            }
            else
            {
                GenerateWanderPath();
            }
        }
    }
    return arrived;
}
