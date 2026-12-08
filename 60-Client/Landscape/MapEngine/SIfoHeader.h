#pragma once

// SIfoHeader: the 12-byte header of the map pack's .ifo files ("JMXV", a 4-character type, a
// 4-character version such as "1003"; no RTTI, the name is ours). SWorld::LoadEnvironmentAndObjectInfo
// (0xA291A0) reads it from environment.ifo (the version goes to SEnvironmentRecord::Serialize) and
// copies it from the front of tile2d.ifo ("1000": the format without the texture column); the text
// files' lines start behind it.

#include <windows.h>
#include <stddef.h>
#include <stdlib.h>         // _byteswap_ulong

struct SIfoHeader
{
    // The version characters as a number, the first one in the high byte ("1003" -> 0x31303033).
    DWORD GetVersion() const
    {
        return _byteswap_ulong(dwVersion);
    }

    char    achSignature[4];    // +0x00 "JMXV"
    char    achType[4];         // +0x04
    DWORD   dwVersion;          // +0x08 the version characters as stored
};

C_ASSERT(offsetof(SIfoHeader, achType)   == 0x04);
C_ASSERT(offsetof(SIfoHeader, dwVersion) == 0x08);
C_ASSERT(sizeof(SIfoHeader) == 12);
