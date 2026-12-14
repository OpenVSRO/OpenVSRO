#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString, LWString
#include "CSOItem.h"

// SStallNetworkEntry: one item offered in a network stall, as the stall network search returns it
// (no RTTI; name ours). The NIF search window (CNIFStallNetwork) and its CIF twin (CIFStallNetwork)
// keep a vector of these per result page; their row slots (CNIFStallNetworkSlot / CIFStallNetworkSlot)
// embed one more (unused) and point at the page entry they show; one static entry per window holds
// the entry being bought (CNIFStallNetwork 0xEEA850, CIFStallNetwork 0xEEAAD0). sizeof 0x240 (the
// page vectors step by 576 bytes).
//
// The constructor (0x6BEAD0) only clears byValid, the two strings and the item; the destructor
// (0x6BEB50) and the copy assignment (0x6C7B80, every field in order) are the compiler's.
// CNIFStallNetwork::ReceiveEntry (0x6C98E0) reads byValid .. n64ItemSerial from the search answer
// (the search answer handler 0x88DCA0), numbers the entry and looks the item name up.
struct SStallNetworkEntry
{
    // 0x6BEAD0
    SStallNetworkEntry();

    // 0x6CA620: the same offer: the stall, the seller, the stall slot, the quantity, the extra value,
    // the price, the item serial and the item name agree (the row number and the item are not
    // compared).
    bool operator==(const SStallNetworkEntry& other) const;

    BYTE        byValid;            // +0x000 1 once read from the search answer
    BYTE        abyPad001[3];
    DWORD       dwStallId;          // +0x004 the stall (sent back with the buy request)
    LString     strSellerName;      // +0x008 the stall owner (the "whisper" button's target)
    BYTE        byStallSlot;        // +0x024 the item's slot in the stall (sent back with the buy request)
    BYTE        byPad025;
    WORD        wQuantity;          // +0x026 shown in the row (control 126), sort key 3
    BYTE        byExtraValue;       // +0x028 shown in the row (control 123), sort key 4; meaning not pinned
    BYTE        abyPad029[7];
    __int64     n64Price;           // +0x030 shown in the row (control 127, gold colour), sort key 5
    __int64     n64ItemSerial;      // +0x038 sent back with the buy request
    DWORD       dwRowNumber;        // +0x040 1-based over all pages (page * 15 + n), sort key 1
    DWORD       dwPad044;
    CSOItem     item;               // +0x048 the offered item
    LWString    strItemName;        // +0x218 the item's name text (control 125), sort key 2
    DWORD       dwPreviewQuantity;  // +0x234 the quantity of the row's tooltip item (never filled in)
    BYTE        byReserved238;      // +0x238 copied only
    BYTE        abyPad239[7];
};

C_ASSERT(offsetof(SStallNetworkEntry, dwStallId)         == 4);
C_ASSERT(offsetof(SStallNetworkEntry, strSellerName)     == 8);
C_ASSERT(offsetof(SStallNetworkEntry, byStallSlot) == (sizeof(void*) == 8 ? 40 : 0x024));
C_ASSERT(offsetof(SStallNetworkEntry, wQuantity) == (sizeof(void*) == 8 ? 42 : 0x026));
C_ASSERT(offsetof(SStallNetworkEntry, byExtraValue) == (sizeof(void*) == 8 ? 44 : 0x028));
C_ASSERT(offsetof(SStallNetworkEntry, n64Price) == (sizeof(void*) == 8 ? 56 : 0x030));
C_ASSERT(offsetof(SStallNetworkEntry, n64ItemSerial) == (sizeof(void*) == 8 ? 64 : 0x038));
C_ASSERT(offsetof(SStallNetworkEntry, dwRowNumber) == (sizeof(void*) == 8 ? 72 : 0x040));
C_ASSERT(offsetof(SStallNetworkEntry, item) == (sizeof(void*) == 8 ? 80 : 0x048));
C_ASSERT(offsetof(SStallNetworkEntry, strItemName)       == (sizeof(void*) == 8 ? 616 : 0x218));
C_ASSERT(offsetof(SStallNetworkEntry, dwPreviewQuantity) == (sizeof(void*) == 8 ? 648 : 0x234));
C_ASSERT(offsetof(SStallNetworkEntry, byReserved238) == (sizeof(void*) == 8 ? 652 : 0x238));
C_ASSERT(sizeof(SStallNetworkEntry) == (sizeof(void*) == 8 ? 664 : 0x240));

// One result page of the stall network search (an element of the windows' page vectors).
typedef LVector<SStallNetworkEntry>::Type StallNetworkPage;
