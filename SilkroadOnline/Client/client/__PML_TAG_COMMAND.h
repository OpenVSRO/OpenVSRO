#pragma once

#include <windows.h>
#include <stddef.h>
#include "__PML_TAG_BASIC.h"
#include "BSLib/PoolStl.h"   // LMap<DWORD,DWORD>::Type : the pooled std::map of parsed attributes

class CPMLParser;             // CPMLParser.h (the markup parser that drives the tags)
class CStringProcessW;        // gfx/gfxmainframe/StringProcessW.h (the wide token reader)

// __PML_TAG_COMMAND (RTTI .?AU__PML_TAG_COMMAND@@, COL 0xE2C6F8, vftable 0xDE1B1C with exactly two
// slots and NO destructor slot). A markup command tag (<p>, <font>, <table> ...); its derived
// forms are __PML_TAG_IMAGE (<img>) and __PML_TAG_LAYER (<layer>). Pool-allocated through
// CMemPool<"PML03",__PML_TAG_COMMAND,100,1> @0xEEF4E0 (element 0x20) by AllocateCommandTag
// (0x9B53D0). The __PML_TAG_BASIC base sits at +4 because the vptr takes +0.
//
// The two virtuals are the only vtable entries: there is deliberately no virtual destructor (tags
// are deleted non-virtually through the typed pool Free), so ~COMMAND is ported as the non-virtual
// Destroy() helper below. Declaring a virtual dtor would insert slot 0 and break the 2-slot layout.
struct __PML_TAG_COMMAND : __PML_TAG_BASIC
{
    // 0x9B5250: inline BASIC init (type 0 then 2, id 0), install the COMMAND vftable, construct the
    // empty attribute map, and clear m_btKind / m_dwTagId / m_btClosing.
    __PML_TAG_COMMAND();

    // slot 0 (0x9B6000): parse the tag's opening/closing form; stores kind and tag id, dispatches
    // table tags to the parser, returns TRUE when the tag is recognised.
    virtual BOOL ParseCommand(CPMLParser* pParser, int nTagId, BOOL bClosing, CStringProcessW* pReader);
    // slot 1 (0x9B6600): parse one attribute value into m_mapAttrs keyed by attribute id.
    virtual void ParseAttribute(CPMLParser* pParser, int nAttrId, CStringProcessW* pReader);

    // 0x9B5140 / 0x9B5180: tear the attribute map down (the original has no virtual dtor). bFree
    // mirrors the scalar-deleting thunk's low bit: when set the object is released with CRT free
    // (the allocation came from the pool, a known quirk).
    void Destroy(BOOL bFree);

    BYTE                     m_btKind;      // +0x0C 0 generic, 1 image, 2 layer
    BYTE                     m_btClosing;   // +0x0D 0 opening, 1 closing, 2 br / attributed img-layer
    WORD                     m_wPad;        // +0x0E
    DWORD                    m_dwTagId;     // +0x10 resolved tag id (2..14), 0 = unknown
    LMap<DWORD,DWORD>::Type  m_mapAttrs;    // +0x14 attribute id -> parsed value
};

C_ASSERT(sizeof(__PML_TAG_COMMAND) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(__PML_TAG_COMMAND, m_btKind) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(__PML_TAG_COMMAND, m_btClosing) == (sizeof(void*) == 8 ? 17 : 0x0D));
C_ASSERT(offsetof(__PML_TAG_COMMAND, m_dwTagId) == (sizeof(void*) == 8 ? 20 : 0x10));
C_ASSERT(offsetof(__PML_TAG_COMMAND, m_mapAttrs) == (sizeof(void*) == 8 ? 24 : 0x14));
