#pragma once

// CRefShopTabData.h: CRefShopTabData, one row of the shop-tab ref table (a store tab plus its
// goods slots). No RTTI; struct/member names ours. Created and read by the data loader 0x952890
// (new 0x58), filed under the id Parse returns (CGlobalDataManager maps +0x368 and +0x374). One
// class per file. Own vftable (0xDE1240, 1 slot = scalar deleting dtor). Not to be confused with
// the simpler CShopTabData (Data/ShopTabData.h).

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, BYTE

#include "BSLib/PoolStl.h"          // LWString, LVector<T>::Type

class CSOPackageItem;               // CSOPackageItem.h (the goods: MemCacheAlloc(60), owned)

// SRefShopTabData (0x54): record part, placed at the owner+4.
struct SRefShopTabData
{
    int                             nService;       // +00
    int                             nID;            // +04  (the key, Parse's return)
    LWString                        strCodeName;    // +08
    int                             nRefTabID;      // +24  resolved reference-tab id
    LWString                        strNameStrID;   // +28  text-table key
    LVector<CSOPackageItem*>::Type  vecGoods;       // +44  240 goods slots
};

C_ASSERT(sizeof(LVector<CSOPackageItem*>::Type) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(sizeof(SRefShopTabData) == (sizeof(void*) == 8 ? 104 : 0x54));
C_ASSERT(FIELD_OFFSET(SRefShopTabData, strCodeName) == 8);
C_ASSERT(FIELD_OFFSET(SRefShopTabData, nRefTabID) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(FIELD_OFFSET(SRefShopTabData, strNameStrID) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(FIELD_OFFSET(SRefShopTabData, vecGoods) == (sizeof(void*) == 8 ? 80 : 0x44));

class CStringProcessW;
struct STRING_SEPARATORS_W;
class CRefPackageItemData;          // Data/CRefPackageItemData.h; SetGoodsSlot reads its GetData()->nID

// CRefShopTabData (vftable 0xDE1240, 1 slot), size 0x58.
class CRefShopTabData
{
public:
    // 0x985960
    CRefShopTabData();
    // 0x9857F0 (scalar deleting dtor 0x985A10)
    virtual ~CRefShopTabData();                                                 // 0

    // 0x985A30
    SRefShopTabData* GetData();
    // 0x985060: service, id, code name, a reference-tab code name (resolved to a tab id) and the
    // name-string key. Returns the id.
    int Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x985590: builds a CSOPackageItem for the package and stores it in goods slot bySlot.
    void SetGoodsSlot(CRefPackageItemData* pPackage, BYTE bySlot);

public:
    SRefShopTabData m_Data;         // +04
};

C_ASSERT(FIELD_OFFSET(CRefShopTabData, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CRefShopTabData) == (sizeof(void*) == 8 ? 112 : 0x58));
