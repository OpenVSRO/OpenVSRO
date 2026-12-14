#pragma once

#include <windows.h>

// CEFGlobal (RTTI .?AVCEFGlobal@@, vftable 0x00E0F6F4). Polymorphic root with no base and no data
// members: the object is a bare vptr. Both the constructor (0xCAFD30) and the non-deleting
// destructor (0xCAFD40) do nothing but (re)install the vftable, and the one vtable slot is the
// compiler-emitted scalar deleting destructor. Exact object size is unproven beyond the vptr
// prefix (G87); a vptr-only 4-byte object is the working hypothesis.
class CEFGlobal
{
public:
    // 0xCAFD30: install the CEFGlobal vftable and return this.
    CEFGlobal();
    // 0xCAFD40: reset the vftable only; no field cleanup and no free (the scalar deleting thunk in
    // vtable slot 0 is compiler-emitted).
    virtual ~CEFGlobal();
};

C_ASSERT(sizeof(CEFGlobal) == (sizeof(void*) == 8 ? 8 : 4));
