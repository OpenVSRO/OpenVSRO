#pragma once

#include <windows.h>
#include <stddef.h>
#include "__PML_TAG_BASIC.h"
#include "BSLib/PoolStl.h"   // LWString : the client's pooled (allocator_nonthread) std::wstring

// __PML_TAG_STRING (sibling of the COMMAND family, no RTTI of its own). A text run produced by
// CPMLParser::AddTextTag (0x9B4BD0, pool CMemPool<"PML02",__PML_TAG_STRING,100,1> @0xEEF488):
// m_btType = 1 and m_dwId = the running text-node id (1 for the first, else last+1). It derives
// from __PML_TAG_BASIC (+0) and adds one wide string; it has no member functions of its own and is
// built entirely inline by AddTextTag.
struct __PML_TAG_STRING : __PML_TAG_BASIC
{
    LWString m_strText;   // +0x08 the run of text between tags
};

C_ASSERT(sizeof(__PML_TAG_STRING) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(__PML_TAG_STRING, m_strText) == 0x08);
