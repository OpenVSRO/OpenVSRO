#include "CMallItemData.h"

#include "Client/Data/CShopItemData.h"         // CShopItemData::GetItem

// 0x0097F9F0
CMallItemData::CMallItemData()
{
    m_key.dwShopId = 0;
    m_key.byTab    = 0;
    m_key.bySlot   = 0;
    m_shopItemRef  = NULL;
    m_pPackageItem = NULL;
    m_value14     = 0;
    m_value18     = 0;
}

// 0x0097FA10
CMallItemData::~CMallItemData()
{
    // Non-deleting destructor: reset the vptr only; nothing is owned.
}

// 0x0097FA40
void CMallItemData::SetMallValues(DWORD dwShopId, int value14, BYTE byTab, BYTE bySlot,
                                  CSOPackageItem* pPackageItem, int value18)
{
    m_key.dwShopId = dwShopId;
    m_value14      = value14;
    m_key.byTab    = byTab;
    m_key.bySlot   = bySlot;
    m_pPackageItem = pPackageItem;
    m_value18      = value18;
}

// 0x0097FA20 (dead, unreferenced in the original)
int CMallItemData::SetShopItemData(DWORD dwShopId, BYTE byTab, BYTE bySlot, CShopItemData* pShopItem)
{
    int packedResult = (int)dwShopId;
    m_key.dwShopId = dwShopId;
    *((BYTE*)&packedResult) = bySlot;    // LOBYTE = bySlot, matching the original EAX shape
    m_key.byTab    = byTab;
    m_key.bySlot   = bySlot;
    m_shopItemRef  = pShopItem;
    return packedResult;
}

// 0x0097FA80
CShopItemData* CMallItemData::GetShopItem()
{
    return m_shopItemRef;
}

// 0x0097FAA0
CSOItem* CMallItemData::GetReferencedShopValue()
{
    return GetShopItem()->GetItem();
}
