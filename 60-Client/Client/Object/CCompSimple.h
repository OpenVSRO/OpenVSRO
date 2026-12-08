#pragma once

#include <stddef.h>
#include "CCompoundObj.h"

// CCompSimple (RTTI .?AVCCompSimple@@, vftable 0xE0CFD4). Direct base CCompoundObj at +0 (nonvirtual);
// full chain CCompSimple(+0) -> CCompoundObj(+0) -> ICompoundObj(+0). Like CCompBldg, a thin
// specialization that installs its own vftable over the compound-object layout and adds no data members
// of its own (the constructor writes only the vptr).
//
// This wave ports the two structural members proven by the G911 seed: the constructor and the
// non-deleting destructor. The scalar-deleting-destructor thunk (vtable slot 0) is emitted by the
// compiler from the virtual destructor though it is not separately listed in the seed. The overridden
// operation slots are not in this dump and land in a later wave, so the class stays abstract here (it
// inherits CCompoundObj's still-pure interface slots) and is never instantiated.
class CCompSimple : public CCompoundObj
{
public:
    // 0xC1FC00: run the CCompoundObj base constructor, then install the CCompSimple vftable (0xE0CFD4).
    CCompSimple();
    // 0xC1FC20 non-deleting destructor (reinstall vftable, tail-call the base destructor); the compiler
    // also emits the scalar-deleting-destructor thunk for vtable slot 0.
    virtual ~CCompSimple();
};
