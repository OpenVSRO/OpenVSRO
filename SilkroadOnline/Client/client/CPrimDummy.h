#pragma once

#include <windows.h>
#include "client/CPrimNode.h"   // base (ported)

// CPrimDummy (RTTI .?AVCPrimDummy@@, vftable 0xE0C138, 4 slots) : public CPrimNode. sizeof 0x24.
//
// A dummy (attachment-point) node of a skeleton primitive (CPrimBranch). Adds no members over CPrimNode;
// it only tags the base format word with the dummy format (0x10002) and overrides the destructor slot.
// Allocated from its per-format pool (CMemPool<...,CPrimDummy,1000,1> @0x11132B8, allocator 0xBC5390),
// never plain-new'd. Load / GetName / Release (slots 1..3) are inherited unchanged from CPrimNode.
// Source compiland: objengine PrimSkeleton.cpp. Obj in CPrimDummy.cpp (ctor 0xBFB960, dtor 0xBFB9B0).
class CPrimDummy : public CPrimNode
{
public:
    // 0xBFB960: CPrimNode() runs first; install the vftable, then set the format word to 0x10002 (dummy).
    CPrimDummy();

    // slot 0 (0xBFB9B0): the base CPrimNode destructor (virtual) does all teardown; the compiler emits
    // the scalar deleting thunk (free(this) when flags bit0 is set).
    virtual ~CPrimDummy();
};

#ifdef _WIN64
C_ASSERT(sizeof(void*) == 8);
#else
C_ASSERT(sizeof(void*) == 4);
#endif
C_ASSERT(sizeof(CPrimDummy) == (sizeof(void*) == 8 ? 64 : 0x24));   // no own members over CPrimNode
