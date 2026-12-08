#pragma once

// CRefPricePolicyOfItem.h: CRefPricePolicyOfItem, one row of the shop price-policy ref table. No
// RTTI; struct/member names ours. Created and read by the data loader 0x952890 (new 0x28), filed
// under the package id Parse returns (CGlobalDataManager map +0x350). One class per file. Own
// vftable (0xDE11F0, 1 slot = scalar deleting dtor). The record holds __int64 cost fields, so it
// is 8-aligned and sits at the owner+8 (the owner+4 is an alignment gap).

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, DWORD

// SRefPricePolicyOfItem (0x20): record part, placed at the owner+8.
struct SRefPricePolicyOfItem
{
    int     nID;                    // +00
    int     nPackageID;             // +04  resolved package id (the key, Parse's return)
    int     nPaymentDevice;         // +08
    DWORD   dwPad0C;                // +0C  alignment gap, never written (quirk)
    __int64 llPreviousCost;         // +10
    __int64 llCost;                 // +18
};

C_ASSERT(sizeof(SRefPricePolicyOfItem) == 0x20);
C_ASSERT(FIELD_OFFSET(SRefPricePolicyOfItem, nPackageID) == 0x04);
C_ASSERT(FIELD_OFFSET(SRefPricePolicyOfItem, nPaymentDevice) == 0x08);
C_ASSERT(FIELD_OFFSET(SRefPricePolicyOfItem, llPreviousCost) == 0x10);
C_ASSERT(FIELD_OFFSET(SRefPricePolicyOfItem, llCost) == 0x18);

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CRefPricePolicyOfItem (vftable 0xDE11F0, 1 slot), size 0x28.
class CRefPricePolicyOfItem
{
public:
    // 0x981B40
    CRefPricePolicyOfItem();
    // 0x981B60 (scalar deleting dtor 0x981B80)
    virtual ~CRefPricePolicyOfItem();                                           // 0

    // 0x981B70 (record at this+8)
    SRefPricePolicyOfItem* GetData();
    // 0x981BA0: id, package code name (resolved to a package id), payment device, previous cost
    // and cost. Returns the resolved package id.
    int Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SRefPricePolicyOfItem m_Data;   // +08 (the owner+4 is an 8-align gap)
};

C_ASSERT(FIELD_OFFSET(CRefPricePolicyOfItem, m_Data) == 0x08);
C_ASSERT(sizeof(CRefPricePolicyOfItem) == 0x28);
