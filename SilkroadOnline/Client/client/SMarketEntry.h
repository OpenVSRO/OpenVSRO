#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include <time.h>             // __time32_t
#include "BSLib/PoolStl.h"    // LString, LWString, LVector
#include "CSOItem.h"

// SMarketEntry: one item of the open market (no RTTI; name ours): a registration of the local player
// (CNIFOpenMarketRegistrationWnd), a sold / expired registration waiting to be settled
// (CNIFOpenMarketBalanceWnd), or a search result (CNIFOpenMarketSearchWnd). The three windows keep a
// vector of these per page of 10; their row slots embed one more (unused) and point at the page entry
// they show. One static entry per window holds the entry being worked on (0xEE8950 balance, 0xEE8BD0
// registration, 0xEE8EB8 search). sizeof 0x260 (the page vectors step by 608 bytes).
//
// The original compiles three copies of the record - one per window source file - with the same
// layout; their constructors differ only in which plain fields they clear (0x5D5AA0 balance: +0x00 ..
// +0x24 and the price; 0x5DEB20 registration: the same without the expiry time; 0x5E9CC0 search: only
// bValid). The one constructor here clears the balance set, the largest one. The copy constructors
// (0x5D2CF0 balance, 0x5D2E20 registration, 0x5F0EF0 search), the copy assignments (0x5DAEA0,
// 0x5E4FB0, 0x5F1080) and the destructors (0x5CE870 balance, 0x5CE920 registration, 0x5E9D40 search)
// are the compiler's.
//
// The packet handlers of the market (CNetProcessThird 0x8A31D0 / 0x8A3470 / 0x8A38A0) and the search
// answer (CNIFOpenMarketSearchWnd::AddSearchResultRow 0x5F2880) fill dwId .. tExpire and n64Price;
// the windows number the rows (dwRowNumber). The fields marked "never filled" are only copied,
// compared and used as sort keys (the record looks derived from the stall network entry,
// SStallNetworkEntry).
struct SMarketEntry
{
    // 0x5D5AA0
    SMarketEntry();

    // 0x5E9980 (CNIFOpenMarketSearchSlot::IsShowing 0x5F44A0, CNIFOpenMarketSearchWnd::RemovePurchased
    // Item): the same search result: dwReserved28, the seller, wReserved4A, byReserved4C, the price,
    // n64Reserved58, the item name and the id agree.
    bool IsSameSearchResult(const SMarketEntry& other) const;
    // 0x5F4360 (CNIFOpenMarketRegistrationSlot::IsShowing 0x5F44B0): the same registration:
    // dwReserved28, the seller, byItemSlot, the quantity, byReserved49, the price, n64Reserved58 and
    // the item name agree.
    bool IsSameRegistration(const SMarketEntry& other) const;
    // 0x5F4400 (CNIFOpenMarketBalanceSlot::IsShowing 0x5F44C0): the same balance entry: dwReserved28,
    // the seller, byItemSlot, wReserved4A, byReserved4C, the price, n64Reserved58 and the item name
    // agree.
    bool IsSameBalanceEntry(const SMarketEntry& other) const;

    DWORD       dwId;               // +0x000 the market's id of the registration (sent back in the requests)
    BYTE        byState;            // +0x004 0 on sale (the row shows the minutes left), 1 sold, 2 expired
    BYTE        abyPad005[3];
    DWORD       dwRefItemId;        // +0x008 the item's object id (name, icon, level)
    DWORD       dwQuantity;         // +0x00C shown in the row (control 13), sort key 4 of the
                                    //        registration and search pages
    __int64     n64Deposit;         // +0x010 added to the settled total (CNIFOpenMarketBalanceWnd::
                                    //        UpdateTotalsTexts); the registration page's total
    __int64     n64Commission;      // +0x018 taken from the settled total
    __time32_t  tExpire;            // +0x020 the end of the sale (server time)
    BYTE        bValid;             // +0x024 1 once added to a page
    BYTE        abyPad025[3];
    DWORD       dwReserved28;       // +0x028 never filled (compared)
    LString     strSellerName;      // +0x02C the seller (search results; the whisper target)
    BYTE        byItemSlot;         // +0x048 the inventory slot of a bought search result (the purchase
                                    //        answer 0x89AC00 sets it in CNIFOpenMarketSearchWnd::s_buyEntry)
    BYTE        byReserved49;       // +0x049 never filled; sort key 2 of the registration page
    WORD        wReserved4A;        // +0x04A never filled; sort key 4 of the balance page
    BYTE        byReserved4C;       // +0x04C never filled; sort key 2 of the balance and search pages
    BYTE        abyPad04D[3];
    __int64     n64Price;           // +0x050 the asking price (control 14, gold colour), sort key 5
    __int64     n64Reserved58;      // +0x058 never filled (compared)
    DWORD       dwRowNumber;        // +0x060 1-based over all pages (page * 10 + n), sort key 1
    DWORD       dwPad064;
    CSOItem     item;               // +0x068 the item (the registration and search rows show it)
    LWString    strItemName;        // +0x238 never filled; sort key 3
    DWORD       dwReserved254;      // +0x254 copied only
    BYTE        byReserved258;      // +0x258 copied only
    BYTE        abyPad259[7];
};

C_ASSERT(offsetof(SMarketEntry, byState)        == 0x004);
C_ASSERT(offsetof(SMarketEntry, dwRefItemId)    == 0x008);
C_ASSERT(offsetof(SMarketEntry, dwQuantity)     == 0x00C);
C_ASSERT(offsetof(SMarketEntry, n64Deposit)     == 0x010);
C_ASSERT(offsetof(SMarketEntry, n64Commission)  == 0x018);
C_ASSERT(offsetof(SMarketEntry, tExpire)        == 0x020);
C_ASSERT(offsetof(SMarketEntry, bValid)         == 0x024);
C_ASSERT(offsetof(SMarketEntry, dwReserved28)   == 0x028);
C_ASSERT(offsetof(SMarketEntry, strSellerName) == (sizeof(void*) == 8 ? 48 : 0x02C));
C_ASSERT(offsetof(SMarketEntry, byItemSlot) == (sizeof(void*) == 8 ? 80 : 0x048));
C_ASSERT(offsetof(SMarketEntry, byReserved49) == (sizeof(void*) == 8 ? 81 : 0x049));
C_ASSERT(offsetof(SMarketEntry, wReserved4A) == (sizeof(void*) == 8 ? 82 : 0x04A));
C_ASSERT(offsetof(SMarketEntry, byReserved4C) == (sizeof(void*) == 8 ? 84 : 0x04C));
C_ASSERT(offsetof(SMarketEntry, n64Price) == (sizeof(void*) == 8 ? 88 : 0x050));
C_ASSERT(offsetof(SMarketEntry, n64Reserved58) == (sizeof(void*) == 8 ? 96 : 0x058));
C_ASSERT(offsetof(SMarketEntry, dwRowNumber) == (sizeof(void*) == 8 ? 104 : 0x060));
C_ASSERT(offsetof(SMarketEntry, item) == (sizeof(void*) == 8 ? 112 : 0x068));
C_ASSERT(offsetof(SMarketEntry, strItemName) == (sizeof(void*) == 8 ? 648 : 0x238));
C_ASSERT(offsetof(SMarketEntry, dwReserved254) == (sizeof(void*) == 8 ? 680 : 0x254));
C_ASSERT(offsetof(SMarketEntry, byReserved258) == (sizeof(void*) == 8 ? 684 : 0x258));
C_ASSERT(sizeof(SMarketEntry) == (sizeof(void*) == 8 ? 696 : 0x260));

// One page of 10 market entries (an element of the windows' page vectors).
typedef LVector<SMarketEntry>::Type MarketPage;
