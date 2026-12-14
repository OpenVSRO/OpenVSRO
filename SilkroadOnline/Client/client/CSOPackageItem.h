#pragma once

#include <windows.h>    // DWORD, C_ASSERT
#include <stddef.h>     // offsetof

#include "BSLib/PoolStl.h"          // LVector
#include "CSObject.h"

class CSOItem;                      // CSOItem.h
class CRefPackageItemData;          // Data/CRefPackageItemData.h

// CSOPackageItem (RTTI .?AVCSOPackageItem@@, vftable 0xDDF304, 7 slots; base CSObject -> CObjChild),
// sizeof 0x3C (MemCacheAlloc(60) at every creation). A shop package (refpackageitem.txt) as the
// items it gives: one CSOItem per scrap row of the package. Built by the shop goods (CRefShopTabData::
// SetGoodsSlot, CRefShopGoodsData::InitializeItem). Only the destructor (slot 2) is overridden. Obj
// SOItem.cpp range (0x8BF090..0x8BF3A0).
class CSOPackageItem : public CSObject
{
public:
    typedef LVector<CSOItem*>::Type ItemVec;

    // 0x8BF150: no items, no package; marked a package (OBJECT_FLAG_PACKAGE).
    CSOPackageItem();
    // 0x8BF1E0 (scalar deleting dtor 0x8BF380, slot 2): deletes every item.
    virtual ~CSOPackageItem();

    // 0x8BF090 (inline)
    ItemVec* GetItems() { return &m_vecItems; }
    // 0x8BF0C0 (inline)
    CRefPackageItemData* GetPackage() { return m_pPackage; }

    // 0x8BF0A0 (index SetPackageReference): the package dwPackageId of the global data manager.
    void SelectPackage(DWORD dwPackageId);
    // 0x8BF3A0 (index BuildPackageItems): one new item per scrap row of the package (its id, plus
    // value, stat rolls, quantity / durability and magic parameters).
    void BuildItems();
    // 0x8BF0D0: two or more items.
    bool HasSeveralItems();
    // 0x8BF310 (index ForEachItemRefresh): every item takes its own item id again (no effect).
    void RefreshItems();

public:
    ItemVec                 m_vecItems;     // +0x28 owned
    CRefPackageItemData*    m_pPackage;     // +0x38
};

C_ASSERT(offsetof(CSOPackageItem, m_vecItems) == (sizeof(void*) == 8 ? 64 : 0x28));
C_ASSERT(offsetof(CSOPackageItem, m_pPackage) == (sizeof(void*) == 8 ? 88 : 0x38));
C_ASSERT(sizeof(CSOPackageItem) == (sizeof(void*) == 8 ? 96 : 0x3C));
