#pragma once

#include <windows.h>
#include "client/CPrimNode.h"   // base (ported)

// CPrimBone (RTTI .?AVCPrimBone@@, vftable 0xE0C124, 4 slots) : public CPrimNode. sizeof 0x24.
//
// A bone node of a skeleton primitive (CPrimBranch). Adds no members over CPrimNode; it only tags the
// base format word with the bone format (0x10001) and overrides the destructor slot. Allocated from its
// per-format pool (CMemPool<...,CPrimBone,1000,1> @0x1113260, allocator 0xBC5320), never plain-new'd.
// Load / GetName / Release (slots 1..3) are inherited unchanged from CPrimNode. Source compiland:
// objengine PrimSkeleton.cpp. Obj in CPrimBone.cpp (ctor 0xBFB930, scalar deleting dtor 0xBFB990).
class CPrimBone : public CPrimNode
{
public:
    // 0xBFB930: CPrimNode() runs first; install the vftable, then set the format word to 0x10001 (bone).
    CPrimBone();

    // slot 0 (0xBFB990): the base CPrimNode destructor (virtual) does all teardown; the compiler emits
    // the scalar deleting thunk (free(this) when flags bit0 is set).
    virtual ~CPrimBone();
};

#ifdef _WIN64
C_ASSERT(sizeof(void*) == 8);
#else
C_ASSERT(sizeof(void*) == 4);
#endif
C_ASSERT(sizeof(CPrimBone) == (sizeof(void*) == 8 ? 64 : 0x24));   // no own members over CPrimNode
