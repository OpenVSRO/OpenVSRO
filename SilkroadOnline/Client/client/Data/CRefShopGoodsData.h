#pragma once

// CRefShopGoodsData.h: CRefShopGoodsData, one row of refshopgoods.txt (a package in a slot of a
// shop tab). RTTI .?AVCRefShopGoodsData@@, vftable 0xDE1220 (1 slot = scalar deleting dtor
// 0x983B50). No base class. CGlobalDataManager::LoadData 0x952890 (data type 40) reads each row into
// a stack object, puts the package into its tab's slot (CRefShopTabData::SetGoodsSlot), builds the
// object's own package item (InitializeItem) and destroys it again. One class per file.

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, BYTE

class CSOPackageItem;               // CSOPackageItem.h
class CStringProcessW;
struct STRING_SEPARATORS_W;

// SRefShopGoodsData (0x10): the record part, at the owner+4 (GetData 0x983B10).
struct SRefShopGoodsData
{
    int     nService;               // +00
    int     nTabID;                 // +04 the shop tab (resolved from its code name)
    int     nPackageID;             // +08 the package (resolved from its code name; ParseRecord's return)
    BYTE    bySlotIndex;            // +0C the goods slot of the tab
    BYTE    abyPad0D[3];            // +0D
};

C_ASSERT(FIELD_OFFSET(SRefShopGoodsData, nPackageID)  == 0x08);
C_ASSERT(FIELD_OFFSET(SRefShopGoodsData, bySlotIndex) == 0x0C);
C_ASSERT(sizeof(SRefShopGoodsData) == 0x10);

class CRefShopGoodsData
{
public:
    // 0x983A70: a new CSOPackageItem (MemCacheAlloc(60) + its ctor 0x8BF150).
    CRefShopGoodsData();
    // 0x983AE0 (scalar deleting dtor 0x983B50): deletes the package item through its vtable (slot 2).
    virtual ~CRefShopGoodsData();                                              // 0

    // 0x983B10 (inline)
    SRefShopGoodsData* GetData() { return &m_Data; }

    // 0x983B70: service, the tab and the package by code name (an unknown name is dereferenced),
    // the slot, then four (int, text) column pairs dropped. Returns the package id.
    int ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x983B20: the package item takes the package and builds its items.
    void InitializeItem();

public:
    SRefShopGoodsData   m_Data;             // +04
    CSOPackageItem*     m_pPackageItem;     // +14 owned
};

C_ASSERT(FIELD_OFFSET(CRefShopGoodsData, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(CRefShopGoodsData, m_pPackageItem) == (sizeof(void*) == 8 ? 24 : 0x14));
C_ASSERT(sizeof(CRefShopGoodsData) == (sizeof(void*) == 8 ? 32 : 0x18));
