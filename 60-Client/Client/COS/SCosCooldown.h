#pragma once

#include <windows.h>                // DWORD, BYTE, C_ASSERT, FIELD_OFFSET

// SCosCooldown: one timed entry of SCOSInfo::m_mapCooldown (no RTTI, name ours). A heap object
// (operator new 0xC in SCOSInfo::AddTimedEntry 0x9A0970, freed with free() by RemoveTimedEntry 0x9A0A30)
// owned by the record and keyed by its slot byte.
struct SCosCooldown
{
    DWORD dwField0;     // +00  the id the entry was added with (an effect / item id)
    BYTE  byField4;     // +04  the slot byte (the map key)
    // +05..+07 padding
    int   nRemaining;   // +08  remaining seconds
};

C_ASSERT(FIELD_OFFSET(SCosCooldown, byField4) == 0x04);
C_ASSERT(FIELD_OFFSET(SCosCooldown, nRemaining) == 0x08);
C_ASSERT(sizeof(SCosCooldown) == 0x0C);
