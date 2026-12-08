#include "SMarketEntry.h"

// 0x5D5AA0
SMarketEntry::SMarketEntry()
    : dwId(0)
    , byState(0)
    , dwRefItemId(0)
    , dwQuantity(0)
    , n64Deposit(0)
    , n64Commission(0)
    , tExpire(0)
    , bValid(0)
    , n64Price(0)
{
    // The strings and the item construct empty; the other fields stay as they are (exact).
}

// 0x5E9980
bool SMarketEntry::IsSameSearchResult(const SMarketEntry& other) const
{
    return dwReserved28 == other.dwReserved28
        && strSellerName == other.strSellerName
        && wReserved4A == other.wReserved4A
        && byReserved4C == other.byReserved4C
        && n64Price == other.n64Price
        && n64Reserved58 == other.n64Reserved58
        && strItemName == other.strItemName
        && dwId == other.dwId;
}

// 0x5F4360
bool SMarketEntry::IsSameRegistration(const SMarketEntry& other) const
{
    return dwReserved28 == other.dwReserved28
        && strSellerName == other.strSellerName
        && byItemSlot == other.byItemSlot
        && dwQuantity == other.dwQuantity
        && byReserved49 == other.byReserved49
        && n64Price == other.n64Price
        && n64Reserved58 == other.n64Reserved58
        && strItemName == other.strItemName;
}

// 0x5F4400
bool SMarketEntry::IsSameBalanceEntry(const SMarketEntry& other) const
{
    return dwReserved28 == other.dwReserved28
        && strSellerName == other.strSellerName
        && byItemSlot == other.byItemSlot
        && wReserved4A == other.wReserved4A
        && byReserved4C == other.byReserved4C
        && n64Price == other.n64Price
        && n64Reserved58 == other.n64Reserved58
        && strItemName == other.strItemName;
}
