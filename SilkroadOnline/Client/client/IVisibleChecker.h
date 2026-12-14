#pragma once

#include <d3dx9math.h>            // D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LList<T>::Type, LVector<T>::Type

// IVisibleChecker (RTTI .?AVIVisibleChecker@@, vtable 0xE0E6C8, 4 slots). Abstract base of
// CVisibleChecker; no data members (sizeof 4, vptr only). Defines the point-visibility interface:
// test one point, or a list/vector of points.
class IVisibleChecker
{
public:
    // 0xC806C0 ctor / 0xC80740 dtor body / 0xC80750 scalar deleting dtor (slot 0).
    virtual ~IVisibleChecker() {}
    // slot 1: whether the single point is visible (occlusion test).
    virtual bool IsPointVisible(const D3DXVECTOR3* pPos) = 0;
    // slot 2: test each point in the list, writing the result back into the node.
    virtual void CheckListVisibility(LList<D3DXVECTOR3>::Type* pList) = 0;
    // slot 3: test each point in the vector, writing the result back into the element.
    virtual void CheckVectorVisibility(LVector<D3DXVECTOR3>::Type* pVector) = 0;
};

C_ASSERT(sizeof(IVisibleChecker) == (sizeof(void*) == 8 ? 8 : 4));
