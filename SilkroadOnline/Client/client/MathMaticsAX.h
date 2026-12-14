#pragma once

// MathMaticsAX.h: CMathMaticsAX (RTTI .?AVCMathMaticsAX@@, vftable 0xDDF1B4: the scalar deleting
// destructor only), the empty base of CLinearAlgebraAX (LinearAlgebraAX.h). No members, no
// methods of its own. Obj MathMaticsAX.cpp (files.tsv 0x8B5D70..; the CLinearAlgebraAX bodies
// 0x8B5C20..0x8B5D50 lie just before it, in the ResIDManager.cpp range).

#include <windows.h>

// CMathMaticsAX, size 4.
class CMathMaticsAX
{
public:
    // 0x8B5D70 (only caller: CLinearAlgebraAX's ctor)
    CMathMaticsAX();
    // 0x8B5D80 (scalar deleting dtor 0x8B5D90)
    virtual ~CMathMaticsAX();                                                   // 0
};

C_ASSERT(sizeof(CMathMaticsAX) == (sizeof(void*) == 8 ? 8 : 4));
