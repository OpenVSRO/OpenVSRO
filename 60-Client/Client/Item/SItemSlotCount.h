#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SItemSlotCount: one (slot, count) pair of SItemOperation::vecSlotCounts (+0x74), the extra slots of the
// server's item move answer of operation 0x2B (SItemOperation::Read 0x87EB50 pushes them; the push
// helper 0x878AB0 copies the four bytes). No RTTI, name ours. Read starts each pair as slot 0xFF,
// count 0.
struct SItemSlotCount
{
    BYTE bySlot;      // +0x00
    BYTE byPad01;     // +0x01
    WORD wCount;      // +0x02
};

C_ASSERT(sizeof(SItemSlotCount) == 4);
C_ASSERT(offsetof(SItemSlotCount, wCount) == 2);
