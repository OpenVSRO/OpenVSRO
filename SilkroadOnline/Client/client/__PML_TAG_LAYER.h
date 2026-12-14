#pragma once

#include <windows.h>
#include <stddef.h>
#include "__PML_TAG_COMMAND.h"

// __PML_TAG_LAYER (RTTI .?AU__PML_TAG_LAYER@@, COL 0xE2C7E4, vftable 0xDE1B34, 2 slots). The
// <layer> tag (tag id 14, m_btKind = 2). Derives non-virtually from __PML_TAG_COMMAND; chain
// LAYER -> COMMAND -> BASIC(+4). Pool CMemPool<"PML05",__PML_TAG_LAYER,100,1> @0xEEF590 (element
// 0x30), Free 0x9B6AF0. It has no own destructor: the COMMAND map teardown is the only one.
struct __PML_TAG_LAYER : __PML_TAG_COMMAND
{
    // 0x9B53A0 (IDA-missed standalone ctor; the pool allocator 0x9B54B0 inlines the same body):
    // COMMAND ctor chain, LAYER vftable, m_btKind = 2, zeroed area rect.
    __PML_TAG_LAYER();

    virtual BOOL ParseCommand(CPMLParser* pParser, int nTagId, BOOL bClosing, CStringProcessW* pReader);
    virtual void ParseAttribute(CPMLParser* pParser, int nAttrId, CStringProcessW* pReader);

    // +0x20 area="l,t,r,b" (attribute id 23), four ints in read order left, top, right, bottom.
    int m_rcArea[4];
};

C_ASSERT(sizeof(__PML_TAG_LAYER) == (sizeof(void*) == 8 ? 56 : 0x30));
C_ASSERT(offsetof(__PML_TAG_LAYER, m_rcArea) == (sizeof(void*) == 8 ? 40 : 0x20));
