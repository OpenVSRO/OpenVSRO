#pragma once

// CRefScrapOfPackageItemData.h: CRefScrapOfPackageItemData, one row of the scrap-of-package-item
// ref table. No RTTI; struct/member names ours. Created and read by the data loader 0x952890
// (new 0xA8), filed under the id Parse returns (CGlobalDataManager map +0x338). One class per
// file. Own vftable (0xDE1210, 1 slot = scalar deleting dtor). The record holds __int64 columns,
// so it is 8-aligned and sits at the owner+8.

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, BYTE

#include "BSLib/PoolStl.h"          // LWString

// SRefScrapOfPackageItemData (0xA0): record part, placed at the owner+8.
struct SRefScrapOfPackageItemData
{
    int      nID;                   // +00
    int      nPackageID;            // +04  resolved package id
    int      nScrapItemID;          // +08  resolved scrap-item id (the key, Parse's return)
    BYTE     byField;               // +0C
    BYTE     _pad0D[3];             // +0D  alignment
    __int64  llA;                   // +10
    int      nB;                    // +18
    BYTE     byC;                   // +1C
    BYTE     _pad1D[3];             // +1D  alignment
    __int64  allV[12];              // +20  (zeroed by the ctor)
    LWString strText;               // +80
};

C_ASSERT(sizeof(SRefScrapOfPackageItemData) == 0xA0);
C_ASSERT(FIELD_OFFSET(SRefScrapOfPackageItemData, nPackageID) == 0x04);
C_ASSERT(FIELD_OFFSET(SRefScrapOfPackageItemData, nScrapItemID) == 0x08);
C_ASSERT(FIELD_OFFSET(SRefScrapOfPackageItemData, byField) == 0x0C);
C_ASSERT(FIELD_OFFSET(SRefScrapOfPackageItemData, llA) == 0x10);
C_ASSERT(FIELD_OFFSET(SRefScrapOfPackageItemData, nB) == 0x18);
C_ASSERT(FIELD_OFFSET(SRefScrapOfPackageItemData, byC) == 0x1C);
C_ASSERT(FIELD_OFFSET(SRefScrapOfPackageItemData, allV) == 0x20);
C_ASSERT(FIELD_OFFSET(SRefScrapOfPackageItemData, strText) == 0x80);

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CRefScrapOfPackageItemData (vftable 0xDE1210, 1 slot), size 0xA8.
class CRefScrapOfPackageItemData
{
public:
    // 0x982410
    CRefScrapOfPackageItemData();
    // 0x9823C0 (scalar deleting dtor 0x9824C0)
    virtual ~CRefScrapOfPackageItemData();                                      // 0

    // 0x9824E0: id, a package code name (resolved) and a scrap-item code name (resolved), then
    // several numeric columns, a 12-entry __int64 array and an optional text column. Returns the
    // resolved scrap-item id, or 0 if the item lookup fails.
    int Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SRefScrapOfPackageItemData m_Data;      // +08 (the owner+4 is an 8-align gap)
};

C_ASSERT(FIELD_OFFSET(CRefScrapOfPackageItemData, m_Data) == 0x08);
C_ASSERT(sizeof(CRefScrapOfPackageItemData) == 0xA8);
