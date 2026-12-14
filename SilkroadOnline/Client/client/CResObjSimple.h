#pragma once

#include "CResObject.h"

// CResObjSimple (RTTI .?AVCResObjSimple@@, vftable 0x00E0B670, 10 slots): the plain resource object
// (no own members or overrides; sizeof 0x314). Pooled (g_poolResObjSimple, "S00071"); the pool's
// allocator 0xBE8DC0 runs CResObject's constructor and installs this vftable.
class CResObjSimple : public CResObject
{
public:
    CResObjSimple() {}
    // slot 0 scalar deleting destructor 0xBE8700
    virtual ~CResObjSimple() {}
};
C_ASSERT(sizeof(CResObjSimple) == (sizeof(void*) == 8 ? 1072 : 0x314));
