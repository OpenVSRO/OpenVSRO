#pragma once

#include <windows.h>
#include <stddef.h>
#include "SMallItemSlotKey.h"

class CShopItemData;    // Data/CShopItemData.h
class CSOItem;          // CSOItem.h
class CSOPackageItem;   // CSOPackageItem.h

// CMallItemData (RTTI .?AVCMallItemData@@, vftable 0x00DE11B0, 1 slot). Polymorphic root, no base.
// A mall shop-item record: the shop / tab / slot it sits in, the package it sells and a reference to a
// CShopItemData. The item mall shops (CIFItemMallShop 0x7CD8B0, CIFNewItemMallShopSlot 0x7E4A90)
// create one per sold package (SetMallValues), and CIFItemMall queues them for a purchase. The one
// vtable slot is the scalar deleting destructor; the non-deleting destructor only resets the vptr, so
// the record owns nothing (the +0x0C CShopItemData and the +0x10 package are borrowed).
class CMallItemData
{
public:
    // 0x0097F9F0: install the vftable and zero every field.
    CMallItemData();

    // 0x0097FA10 is the non-deleting destructor (vptr reset only); vtable slot 0 (0x0097FAB0) is the
    // compiler-emitted scalar deleting destructor thunk.
    virtual ~CMallItemData();

    // 0x0097FA40: store the six mall values (the original's EAX is the pPackageItem argument).
    void SetMallValues(DWORD dwShopId, int value14, BYTE byTab, BYTE bySlot, CSOPackageItem* pPackageItem,
                       int value18);

    // 0x0097FA20: DEAD in the original (no callers). Stores four of the fields; kept for fidelity.
    // Returns the stored shop id with its low byte replaced by bySlot (the original EAX shape).
    int SetShopItemData(DWORD dwShopId, BYTE byTab, BYTE bySlot, CShopItemData* pShopItem);

    // 0x0097FA70 (inline): the shop / tab / slot of the record.
    SMallItemSlotKey* GetSlotKey() { return &m_key; }

    // 0x0097FA80: return the borrowed CShopItemData reference at +0x0C.
    CShopItemData* GetShopItem();

    // 0x0097FA90 (inline): the package the record sells.
    CSOPackageItem* GetPackageItem() { return m_pPackageItem; }

    // 0x0097FAA0: the CSOItem of the +0x0C CShopItemData (CShopItemData::GetItem 0x0095EFF0).
    CSOItem* GetReferencedShopValue();

public:
    SMallItemSlotKey m_key;             // +0x04 shop id, tab, slot
    CShopItemData*   m_shopItemRef;     // +0x0C: borrowed CShopItemData reference (not owned)
    CSOPackageItem*  m_pPackageItem;    // +0x10: borrowed package (not owned)
    int              m_value14;         // +0x14
    int              m_value18;         // +0x18
};

C_ASSERT(offsetof(CMallItemData, m_key) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CMallItemData, m_shopItemRef) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(CMallItemData, m_pPackageItem) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CMallItemData, m_value14) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(CMallItemData, m_value18) == (sizeof(void*) == 8 ? 36 : 0x18));
C_ASSERT(sizeof(CMallItemData) == (sizeof(void*) == 8 ? 40 : 0x1C));
