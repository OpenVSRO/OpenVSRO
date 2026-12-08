#pragma once

#include <windows.h>

// SCachePage.h: one 4 KB page of the container file in CPageCache (name ours). Allocated with
// operator new(0x1008) by CPageCache::AcquirePage 0x100039E2 (nIndex -1, not dirty); page n holds
// the file bytes [n * CACHE_PAGE_SIZE, (n + 1) * CACHE_PAGE_SIZE). A dirty page is written back
// by CPFileManager::WriteCachePage 0x10003B35 (SetFilePointer(nIndex << 12) + WriteFile of abData).

enum
{
    CACHE_PAGE_SHIFT    = 12,
    CACHE_PAGE_SIZE     = 1 << CACHE_PAGE_SHIFT,    // PAGE_SIZE of the "PAGE_SIZE == NumberOfBytesWritten" assert
};

struct SCachePage
{
    int     nIndex;             // +00 page number (-1 = unused)
    BYTE    bDirty;             // +04 written since loaded
    BYTE    abData[CACHE_PAGE_SIZE];    // +05
};

C_ASSERT(FIELD_OFFSET(SCachePage, abData) == 5);
C_ASSERT(sizeof(SCachePage) == 0x1008);
