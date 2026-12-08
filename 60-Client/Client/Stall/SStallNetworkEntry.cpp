#include "SStallNetworkEntry.h"

// 0x6BEAD0
SStallNetworkEntry::SStallNetworkEntry()
    : byValid(0)
{
    // The strings and the item construct empty; the other fields stay as they are (exact).
}

// 0x6CA620
bool SStallNetworkEntry::operator==(const SStallNetworkEntry& other) const
{
    return dwStallId == other.dwStallId
        && strSellerName == other.strSellerName
        && byStallSlot == other.byStallSlot
        && wQuantity == other.wQuantity
        && byExtraValue == other.byExtraValue
        && n64Price == other.n64Price
        && n64ItemSerial == other.n64ItemSerial
        && strItemName == other.strItemName;
}
