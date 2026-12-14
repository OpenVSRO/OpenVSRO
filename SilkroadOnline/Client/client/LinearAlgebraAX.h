#pragma once

// LinearAlgebraAX.h: CLinearAlgebraAX (RTTI .?AVCLinearAlgebraAX@@ : CMathMaticsAX, vftable
// 0xDDF1AC: the scalar deleting destructor only), 2D rotation helpers in doubles. The world map /
// minimap windows (CNIFWorldMap 0x61BAC0.., CIFMinimap 0x662600.., CIFWorldMap 0x692C70..)
// construct one on the stack for each use. The methods do not touch the object (thiscall, the
// result through the hidden pointer, retn 1Ch / 2Ch). Method names ours.

#include "client/MathMaticsAX.h"
#include "client/DoublePoint.h"

// CLinearAlgebraAX, size 4.
class CLinearAlgebraAX : public CMathMaticsAX
{
public:
    // 0x8B5C20
    CLinearAlgebraAX();
    // 0x8B5C40 (scalar deleting dtor 0x8B5D50)
    virtual ~CLinearAlgebraAX();                                                // 0

    // 0x8B5C50: (x, y) rotated by dAngle radians about the origin (cos first, then sin).
    SDoublePoint Rotate(double x, double y, double dAngle);
    // 0x8B5CA0 (no caller): the same rotation, the y term summed in the other order.
    SDoublePoint TurnPoint(double x, double y, double dAngle);
    // 0x8B5CF0 (no caller): the point at dAngle radians on the circle around (cx, cy) through
    // (x, y). The squared x distance is dx times its float-rounded copy (fst / fmul dword).
    SDoublePoint GetCirclePoint(double x, double y, double cx, double cy, double dAngle);
};

C_ASSERT(sizeof(CLinearAlgebraAX) == (sizeof(void*) == 8 ? 8 : 4));
