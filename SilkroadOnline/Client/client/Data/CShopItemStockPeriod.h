#pragma once

// CShopItemStockPeriod.h: CShopItemStockPeriod, one row of the shop-item stock-period ref table
// (a package's begin/end sell window). No RTTI; struct/member names ours. Created and read by the
// data loader 0x952890 (new 0x58), filed under the id Parse returns (CGlobalDataManager map
// +0x4A0). One class per file. Own vftable (0xDE1258, 1 slot = scalar deleting dtor).

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, WORD
#include <time.h>                   // struct tm

C_ASSERT(sizeof(struct tm) == 0x24);    // VC2005 32-bit struct tm

// SShopItemStockPeriod (0x54): record part, placed at the owner+4.
struct SShopItemStockPeriod
{
    int       nID;                  // +00
    WORD      wGroupID;             // +04  resolved mapping group id
    WORD      wPad06;               // +06  alignment
    int       nPackageID;           // +08  resolved package id (the key, Parse's return)
    struct tm tmBegin;              // +0C  (uninitialised unless the begin date parses)
    struct tm tmEnd;                // +30  (uninitialised unless the end date parses)
};

C_ASSERT(sizeof(SShopItemStockPeriod) == 0x54);
C_ASSERT(FIELD_OFFSET(SShopItemStockPeriod, wGroupID) == 0x04);
C_ASSERT(FIELD_OFFSET(SShopItemStockPeriod, nPackageID) == 0x08);
C_ASSERT(FIELD_OFFSET(SShopItemStockPeriod, tmBegin) == 0x0C);
C_ASSERT(FIELD_OFFSET(SShopItemStockPeriod, tmEnd) == 0x30);

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CShopItemStockPeriod (vftable 0xDE1258, 1 slot), size 0x58.
class CShopItemStockPeriod
{
public:
    // 0x9869A0
    CShopItemStockPeriod();
    // 0x9869B0 (scalar deleting dtor 0x9869D0)
    virtual ~CShopItemStockPeriod();                                            // 0

    // 0x9869C0
    SShopItemStockPeriod* GetData();
    // 0x9869F0: id, a mapping code name (resolved to a group id), a package code name (resolved to
    // a package id) and the begin/end date-time strings. Returns the resolved package id.
    int Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SShopItemStockPeriod m_Data;    // +04
};

C_ASSERT(FIELD_OFFSET(CShopItemStockPeriod, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CShopItemStockPeriod) == (sizeof(void*) == 8 ? 96 : 0x58));
