#pragma once

// CShopItemStockQuantity.h: CShopItemStockQuantity, one row of the shop-item stock-quantity ref
// table. No RTTI; struct/member names ours. Created and read by the data loader 0x952890 (new
// 0x14), filed under the WORD group id Parse returns (CGlobalDataManager map +0x3F8). One class
// per file. Own vftable (0xDE1260, 1 slot = scalar deleting dtor).

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, WORD

// SShopItemStockQuantity (0x10): record part, placed at the owner+4.
struct SShopItemStockQuantity
{
    int  nID;                       // +00
    WORD wGroupID;                  // +04  resolved mapping group id (the key, Parse's return)
    WORD wPad06;                    // +06  alignment
    int  nPackageID;                // +08  resolved package id
    WORD wQuantity;                 // +0C
    WORD wPad0E;                    // +0E  alignment
};

C_ASSERT(sizeof(SShopItemStockQuantity) == 0x10);
C_ASSERT(FIELD_OFFSET(SShopItemStockQuantity, wGroupID) == 0x04);
C_ASSERT(FIELD_OFFSET(SShopItemStockQuantity, nPackageID) == 0x08);
C_ASSERT(FIELD_OFFSET(SShopItemStockQuantity, wQuantity) == 0x0C);

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CShopItemStockQuantity (vftable 0xDE1260, 1 slot), size 0x14.
class CShopItemStockQuantity
{
public:
    // 0x986DD0
    CShopItemStockQuantity();
    // 0x986DE0 (scalar deleting dtor 0x986E00)
    virtual ~CShopItemStockQuantity();                                          // 0

    // 0x986E20: id, a mapping code name (resolved to a group id), a package code name (resolved to
    // a package id) and a quantity. Returns the resolved group id (WORD).
    WORD Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SShopItemStockQuantity m_Data;  // +04
};

C_ASSERT(FIELD_OFFSET(CShopItemStockQuantity, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CShopItemStockQuantity) == (sizeof(void*) == 8 ? 24 : 0x14));
