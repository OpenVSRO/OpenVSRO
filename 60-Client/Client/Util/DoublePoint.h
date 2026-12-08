#pragma once

// DoublePoint.h: SDoublePoint, the 2D point of two doubles that CLinearAlgebraAX's methods return
// through the hidden result pointer (LinearAlgebraAX.h). No RTTI, no name in the binary: struct
// and member names ours.

// SDoublePoint (POD), size 0x10.
struct SDoublePoint
{
    double  x;      // +00
    double  y;      // +08
};
