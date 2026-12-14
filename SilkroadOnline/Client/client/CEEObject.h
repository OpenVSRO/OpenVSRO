#pragma once

#include <windows.h>

#include "SEERuntimeClass.h"

// CEEObject (RTTI .?AVCEEObject@@, vftable 0x00E0F970, 1 slot). Root class, no base, vptr only. It is
// the base of the easy-effect object hierarchy (CEFController and the CEFC* controllers); its single
// virtual returns the class's static runtime-class record. There is no virtual destructor here (the
// derived CEFController adds it as slot 1). The standalone constructor in the binary is dead (no
// callers); a default constructor installs the vftable, which is all it did.
class CEEObject
{
public:
    CEEObject();

    // 0xCC4C50 (vslot 0): the address of this class's runtime-class record (0xE0FBC0).
    virtual const SEERuntimeClass* GetRuntimeClass();

public:
    // 0x00E0FBC0 {"CEEObject", 4, NULL, NULL}
    static const SEERuntimeClass classCEEObject;
};

C_ASSERT(sizeof(CEEObject) == (sizeof(void*) == 8 ? 8 : 4));   // vptr only; no data member is accessed by any body
