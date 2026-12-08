#include "CAlloc.h"

#include <stdlib.h>

// CAlloc.cpp: the used extents of a pack container (CPFileManager::RebuildFreeSpaceMap).

// 0x1000A909
CAlloc::CAlloc()
{
}

// 0x1000A93D (body); scalar deleting destructor 0x1000A9E4 (slot 0).
CAlloc::~CAlloc()
{
}

// 0x1000A971
BOOL CAlloc::Add(unsigned __int64 qwPos, DWORD dwSize, BYTE byType)
{
    // Two extents never start at the same position in a sound container.
    if (m_extents.find(qwPos) != m_extents.end())
        abort();

    SAllocExtent extent;
    extent.byType = byType;
    extent.qwPos = qwPos;
    extent.dwSize = dwSize;
    m_extents[qwPos] = extent;
    return TRUE;
}
