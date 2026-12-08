#include "LinearAlgebraAX.h"

#include <math.h>

// 0x8B5C20
CLinearAlgebraAX::CLinearAlgebraAX()
{
}

// 0x8B5C40
CLinearAlgebraAX::~CLinearAlgebraAX()
{
}

// 0x8B5C50 (x87: __CIcos, __CIsin)
SDoublePoint CLinearAlgebraAX::Rotate(double x, double y, double dAngle)
{
    double dCos = cos(dAngle);
    double dSin = sin(dAngle);
    SDoublePoint pt;
    pt.x = dCos * x - dSin * y;
    pt.y = dSin * x + dCos * y;
    return pt;
}

// 0x8B5CA0
SDoublePoint CLinearAlgebraAX::TurnPoint(double x, double y, double dAngle)
{
    double dCos = cos(dAngle);
    double dSin = sin(dAngle);
    SDoublePoint pt;
    pt.x = dCos * x - dSin * y;
    pt.y = y * dCos + x * dSin;
    return pt;
}

// 0x8B5CF0
SDoublePoint CLinearAlgebraAX::GetCirclePoint(double x, double y, double cx, double cy,
                                              double dAngle)
{
    double dDX = cx - x;
    double dDY = cy - y;
    double dRadius = sqrt(dDY * dDY + dDX * (float)dDX);
    SDoublePoint pt;
    pt.x = cos(dAngle) * dRadius + cx;
    pt.y = sin(dAngle) * dRadius + cy;
    return pt;
}
