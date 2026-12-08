#pragma once

#include <windows.h>

#include <map>

#include "SAllocExtent.h"

// CAlloc.h: CAlloc (RTTI .?AVCAlloc@@, vftable 0x10032A0C, 1 slot, 0x10 bytes), the used extents
// of a pack container sorted by position. Only user: CPFileManager::RebuildFreeSpaceMap 0x1000AD9D
// (a stack object; EnumerateUsedSpace 0x1000AA05 adds the header, every directory block and every
// file, the gaps become the free-space map).

class CAlloc
{
public:
    // 0x1000A909
    CAlloc();
    // 0x1000A9E4 (scalar deleting destructor, slot 0); body 0x1000A93D.
    virtual ~CAlloc();

    // 0x1000A971: a new extent at qwPos (abort() when an extent already starts there).
    BOOL Add(unsigned __int64 qwPos, DWORD dwSize, BYTE byType);

public:
    std::map<unsigned __int64, SAllocExtent>    m_extents;  // +04 position -> extent
};

C_ASSERT(FIELD_OFFSET(CAlloc, m_extents) == 4);
C_ASSERT(sizeof(CAlloc) == 0x10);
