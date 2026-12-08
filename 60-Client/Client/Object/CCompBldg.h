#pragma once

#include <stddef.h>
#include "CCompoundObj.h"

// CCompBldg (RTTI .?AVCCompBldg@@, vftable 0xE0CE8C). Direct base CCompoundObj at +0 (nonvirtual);
// full chain CCompBldg(+0) -> CCompoundObj(+0) -> ICompoundObj(+0). CCompBldg is a thin specialization
// that installs its own vftable over the compound-object layout and adds no data members of its own
// (the constructor writes only the vptr; sizeof and field layout are entirely the CCompoundObj base).
//
// This wave ports only the three structural members proven by the G911 seed: the constructor, the
// non-deleting destructor and the scalar-deleting-destructor thunk. The overridden operation slots
// (CCompBldg's own vtable bodies) are not in this dump and land in a later wave, so the class stays
// abstract here (it inherits CCompoundObj's still-pure interface slots) and is never instantiated.
class CCompBldg : public CCompoundObj
{
public:
    // 0xC1FB80: run the CCompoundObj base constructor, then install the CCompBldg vftable (0xE0CE8C).
    CCompBldg();
    // 0xC1FBA0 non-deleting destructor (reinstall vftable, tail-call the base destructor);
    // 0xC1FBE0 is the compiler-emitted scalar-deleting-destructor thunk (vtable slot 0) that also frees
    // the block through the CRT when its flags bit 0 is set. Declaring the destructor virtual reproduces
    // both.
    virtual ~CCompBldg();
};
