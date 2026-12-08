#pragma once

#include <windows.h>    // BYTE, DWORD, C_ASSERT
#include <stddef.h>     // offsetof

// SDungeonEntry (ICPlayer.h, 6 bytes, packed): the dungeon record of CICPlayer at +0x20FF, indexed by
// a dungeon index that ICPlayer.h asserts to be 0 (lines 446 / 451, "byDungeon"; the inlined
// accessors 0x78E540 / 0x6F72D0 copy it as a dword + a word). The constructor zeroes the three fields.
#pragma pack(push, 1)
struct SDungeonEntry
{
    BYTE  byUnknown0;   // +0x00
    DWORD dwUnknown1;   // +0x01
    BYTE  byUnknown5;   // +0x05
};
#pragma pack(pop)
C_ASSERT(offsetof(SDungeonEntry, dwUnknown1) == 0x01);
C_ASSERT(offsetof(SDungeonEntry, byUnknown5) == 0x05);
C_ASSERT(sizeof(SDungeonEntry) == 0x06);
