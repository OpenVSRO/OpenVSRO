#pragma once

#include <windows.h>

// SAllocExtent.h: one used extent of the container file, the value of CAlloc::m_extents (name
// ours; 13 bytes, built field by field by CAlloc::Add 0x1000A971).

#pragma pack(push, 1)
struct SAllocExtent
{
    BYTE                byType;     // +00 the type argument of CAlloc::Add (header / directory / file)
    unsigned __int64    qwPos;      // +01
    DWORD               dwSize;     // +09
};
#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SAllocExtent, qwPos) == 1);
C_ASSERT(FIELD_OFFSET(SAllocExtent, dwSize) == 9);
C_ASSERT(sizeof(SAllocExtent) == 13);
