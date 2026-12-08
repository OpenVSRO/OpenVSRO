#pragma once

#include "EngineCommon/AllocPool.h"

#ifdef SRO_CLIENT

// CAllocPoolAlign16<qwTypeName, nObjSize, nCount, nFlag> (IMemory.h, sro_client only): an untyped
// pool of nObjSize-byte objects with a 16-byte item stride. One RTTI class per instantiation, e.g.
// .?AV?$CAllocPoolAlign16@$0FDDADADADIDBAAAA@$0MA@$0DOI@$00@@
// = CAllocPoolAlign16<0x5330303038310000 ("S00081"), 192, 1000, 1> (vftable 0xE0ABF8: scalar
// deleting destructor 0xBBEB10, CAllocPool's empty slot 1). The client's instances: "S00078" 64,
// "S00079" / "S00080" / "S00081" / "S00082" 192, all 1000 items per block and flag 1.
template <unsigned __int64 qwTypeName, int nObjSize, int nCount, int nFlag>
class CAllocPoolAlign16 : public CAllocPool
{
public:
    // Inline in the static constructors (e.g. 0xBC1CD0): CAllocPool(.., nFlag, TRUE).
    CAllocPoolAlign16() : CAllocPool(qwTypeName, nObjSize, nCount, nFlag, TRUE) {}
    // 0xBBEAB0 / 0xBC1CC0 ...: the vftable store, then CAllocPool's destructor.
    virtual ~CAllocPoolAlign16() {}

    // 0xBBEAC0 / 0xBC1D10 ... (__thiscall): CheckFree, then the item goes back to the free list
    // (not poisoned; the last item in use frees all blocks).
    void Free(void* p)
    {
        CheckFree(p);
        ReleaseItem(p);
    }
};

#endif  // SRO_CLIENT
