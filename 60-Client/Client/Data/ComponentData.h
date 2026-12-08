#pragma once

#include <windows.h>                 // C_ASSERT

// ComponentData (RTTI abstract interface base; vftable 0xe0c154, COL 0xe30424). sizeof 4 = the vptr
// only, NO data members (the "9" in index.tsv was the ctor's code size, not an object size).
//
// The vtable has EXACTLY two slots, both _purecall (0xb436fd) -> two pure virtuals, and NO separate
// destructor slot, so this interface is modelled with no virtual destructor. The two slots' real
// signatures are not recoverable from this binary without a derived class that overrides them; they
// are given placeholder names here.
//
// Ctor 0xbfc270 only installs the vptr (mov eax,ecx; mov [eax],&vftable; retn) -- no defaults, no
// callees, no globals, inlined into derived ctors. With a C++ abstract class the compiler emits that
// vptr store automatically, so the ctor is the implicit compiler-generated one; it is mapped at
// 0xbfc270 -> ComponentData::ComponentData in docs/address-map.tsv.

class ComponentData
{
public:
    // vtable slot 0 (_purecall) -- signature unrecoverable without a derived class
    virtual int VCall0() = 0;
    // vtable slot 1 (_purecall) -- signature unrecoverable without a derived class
    virtual int VCall1() = 0;
};

C_ASSERT(sizeof(ComponentData) == 4);
