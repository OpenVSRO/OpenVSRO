#pragma once

#include <windows.h>
#include <stddef.h>

// CPhysiqueModifier (RTTI .?AVCPhysiqueModifier@@, vftable 0xE0DC98). True leaf, no base.
//
// dead in original: in the Aug 2011 build this is an empty stub. The whole object is just the vptr
// (sizeof 4, no data members). It exists only as the single global singleton g_PhysiqueModifier
// (0x111456C), constructed by a CRT static-init stub and destroyed via atexit. The one non-trivial
// virtual slot (scalar-deleting destructor) is never reached because nothing ever `new`s the class.
// The name hints at a skin/bone physique modifier, but no such logic survives in this build.
class CPhysiqueModifier
{
public:
    // 0xC52120: install the vftable; no fields to initialise.
    CPhysiqueModifier() {}
    // slot 0: destructor. Body 0xC52130 resets the vptr only; the scalar-deleting thunk 0xC52250
    // (dtor + CRT free when flags&1) is dead — present in the vtable but never invoked.
    virtual ~CPhysiqueModifier() {}
    // 0xC52140 (nullsub_3747): empty hook called once from CObjRenderer::Initialize (0xC42FF0) with
    // ecx=&g_PhysiqueModifier. Role unknown; kept as a real (empty) member so the call site resolves.
    void Initialize() {}
};

C_ASSERT(sizeof(CPhysiqueModifier) == (sizeof(void*) == 8 ? 8 : 4));

// Static singleton instance (0x111456C). A C++ file-scope object reproduces the original's CRT
// static-init construction (stub 0xD7A6E0) and atexit destruction (stub 0xD7EA70).
extern CPhysiqueModifier g_PhysiqueModifier;
