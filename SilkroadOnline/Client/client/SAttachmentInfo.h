#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LVector

struct SAttachmentInfo;

// One attachment entry of a resource (12 bytes; initialiser 0xBBDA10 sets -1, -1, NULL).
struct SAttachmentEntry
{
    SAttachmentEntry() : nSlot(-1), nPrimitiveKey(-1), pOwner(0) {}

    int               nSlot;           // +0x00
    int               nPrimitiveKey;   // +0x04 the key CResAttachable::RemovePrimitive drops the entry by
    SAttachmentInfo*  pOwner;          // +0x08 the info block holding the entry
};
C_ASSERT(sizeof(SAttachmentEntry) == (sizeof(void*) == 8 ? 16 : 0x0C));

// SAttachmentInfo: the attachment block of an attachable resource (CResAttachable +0x314, returned by
// its GetAttachmentInfo slot). Constructor 0xBBE9F0, Reset 0xBBE8B0.
struct SAttachmentInfo
{
    // 0xBBE9F0
    SAttachmentInfo()
    {
        Reset();
    }

    // 0xBBE8B0: both ids -1, the flags 0, no entries.
    void Reset()
    {
        nAttachType = -1;
        nAttachKind = -1;
        dwFlags     = 0;
        vecEntries.erase(vecEntries.begin(), vecEntries.end());
    }

    int                                nAttachType;   // +0x00
    int                                nAttachKind;   // +0x04 CResChar sets 13
    DWORD                              dwFlags;       // +0x08
    LVector<SAttachmentEntry>::Type    vecEntries;    // +0x0C
};
C_ASSERT(offsetof(SAttachmentInfo, vecEntries) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(sizeof(SAttachmentInfo) == (sizeof(void*) == 8 ? 40 : 0x1C));
