#pragma once

#include <windows.h>
#include <stddef.h>

// __PML_TAG_BASIC (RTTI .?AU__PML_TAG_BASIC@@, TD 0xEC4A04). The vtable-less DATA root of the PML
// markup tag chain: BASIC <- __PML_TAG_COMMAND <- {__PML_TAG_IMAGE, __PML_TAG_LAYER}; sibling
// __PML_TAG_STRING : BASIC (see __PML_TAG_STRING.h). It has no vftable and no member functions of
// its own; m_btType is the manual kind discriminator that replaces RTTI, and the derived
// constructors inline its zero-init (byte 0, dword 0). Because BASIC carries no vptr, it sits at
// +4 of COMMAND (R1 0xE2C744, PMD mdisp 4), after COMMAND's own vptr, which MSVC lays out
// automatically from `struct __PML_TAG_COMMAND : __PML_TAG_BASIC`.
//
// A dead CMemPool<"PML01",__PML_TAG_BASIC,100,1> global lives at 0xEEF430 (static ctor 0xD76140)
// but no allocate routine references it: BASIC is never instantiated alone.
struct __PML_TAG_BASIC
{
    BYTE  m_btType;   // +0x00 tag-kind discriminator: 1 = STRING, 2 = COMMAND family
    DWORD m_dwId;     // +0x04 running text-node id (STRING); stays 0 for COMMAND
};

C_ASSERT(sizeof(__PML_TAG_BASIC) == 8);
C_ASSERT(offsetof(__PML_TAG_BASIC, m_dwId) == 4);
