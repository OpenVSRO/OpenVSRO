#pragma once

#include <windows.h>
#include <stddef.h>
#include "__PML_TAG_COMMAND.h"
#include "BSLib/PoolStl.h"   // LWString

// __PML_TAG_IMAGE (RTTI .?AU__PML_TAG_IMAGE@@, COL 0xE2C794, vftable 0xDE1B28, 2 slots). The <img>
// tag (tag id 13, m_btKind = 1). Derives non-virtually from __PML_TAG_COMMAND (shared vptr), so
// IMAGE -> COMMAND -> BASIC(+4). Pool CMemPool<"PML04",__PML_TAG_IMAGE,100,1> @0xEEF538 (element
// 0x5C), allocator AllocateImageTag 0x9B5440, Free 0x9B6A90.
struct __PML_TAG_IMAGE : __PML_TAG_COMMAND
{
    // 0x9B5300: chain the COMMAND ctor, install the IMAGE vftable, set m_btKind = 1, clear m_strSrc
    // and preset the four UV corners to the full (0,0)-(1,1) quad.
    __PML_TAG_IMAGE();

    virtual BOOL ParseCommand(CPMLParser* pParser, int nTagId, BOOL bClosing, CStringProcessW* pReader);
    virtual void ParseAttribute(CPMLParser* pParser, int nAttrId, CStringProcessW* pReader);

    // 0x9B68F0: free m_strSrc's buffer and tear the COMMAND attribute map down. The pool Free runs
    // this body; there is no vtable dtor slot.
    void Destroy();

    LWString m_strSrc;      // +0x20 src="..." (attribute id 21)
    float    m_fUV[8];      // +0x3C four (u,v) corners, filled from uv="..." (attribute id 22)
};

C_ASSERT(sizeof(__PML_TAG_IMAGE) == (sizeof(void*) == 8 ? 104 : 0x5C));
C_ASSERT(offsetof(__PML_TAG_IMAGE, m_strSrc) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(__PML_TAG_IMAGE, m_fUV) == (sizeof(void*) == 8 ? 72 : 0x3C));
