#pragma once

// CRefPackageItemData.h: CRefPackageItemData, one row of refpackageitem.txt (a shop package: its
// code name, text keys and icon), the scrap rows of refscrapofpackageitem.txt that make it up and its
// prices of refpricepolicyofitem.txt. RTTI .?AVCRefPackageItemData@@, vftable 0xDE11E8 (1 slot =
// scalar deleting dtor 0x981AE0). No base class. Created by CGlobalDataManager::LoadData 0x952890
// (data type 39, new 0x138) and filed under its id (CGlobalDataManager +0x344). One class per file.

#include <windows.h>                // C_ASSERT, FIELD_OFFSET

#include "BSLib/PoolStl.h"          // LString, LWString, LVector<T>::Type
#include "client/Data/SPackagePaymentData.h"

class CRefScrapOfPackageItemData;   // Data/CRefScrapOfPackageItemData.h (owned by the manager map)
class CRefPricePolicyOfItem;        // Data/CRefPricePolicyOfItem.h
class CStringProcessW;
struct STRING_SEPARATORS_W;

// SRefPackageItemData (0xB4): the record part, at the owner+8 (GetData 0x9809B0). Columns of
// refpackageitem.txt; built by 0x981040 (the strings) and torn down by 0x9810A0.
struct SRefPackageItemData
{
    // 0x981040: the strings empty (the numbers are left to ParseRecord).
    SRefPackageItemData();
    // 0x9810A0
    ~SRefPackageItemData();

    int         nService;           // +00
    int         nID;                // +04 (ParseRecord's return)
    LWString    strCodeName;        // +08 CodeName128
    WORD        wSaleTag;           // +24 SaleTag
    WORD        wPad26;             // +26
    LWString    strExpandTerm;      // +28 ExpandTerm
    LWString    strNameStrID;       // +44 NameStrID
    LWString    strDescStrID;       // +60 DescStrID
    LString     strAssocFileIcon;   // +7C AssocFileIcon (lowercased, "icon\" in front)
    LWString    str98;              // +98 no writer or reader in the binary
};

C_ASSERT(FIELD_OFFSET(SRefPackageItemData, strCodeName)      == 0x08);
C_ASSERT(FIELD_OFFSET(SRefPackageItemData, wSaleTag) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(FIELD_OFFSET(SRefPackageItemData, strExpandTerm) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(FIELD_OFFSET(SRefPackageItemData, strNameStrID) == (sizeof(void*) == 8 ? 80 : 0x44));
C_ASSERT(FIELD_OFFSET(SRefPackageItemData, strDescStrID) == (sizeof(void*) == 8 ? 112 : 0x60));
C_ASSERT(FIELD_OFFSET(SRefPackageItemData, strAssocFileIcon) == (sizeof(void*) == 8 ? 144 : 0x7C));
C_ASSERT(FIELD_OFFSET(SRefPackageItemData, str98) == (sizeof(void*) == 8 ? 176 : 0x98));
C_ASSERT(sizeof(SRefPackageItemData) == (sizeof(void*) == 8 ? 208 : 0xB4));

class CRefPackageItemData
{
public:
    // 0x981920: the record's strings, the scrap list empty, the prices reset.
    CRefPackageItemData();
    // 0x9819C0 (scalar deleting dtor 0x981AE0): the scraps are not deleted (the manager owns them).
    virtual ~CRefPackageItemData();                                            // 0

    // 0x9809B0 (inline)
    SRefPackageItemData* GetData() { return &m_Data; }
    // 0x9809A0 (inline)
    LVector<CRefScrapOfPackageItemData*>::Type* GetItems() { return &m_vecItems; }
    // 0x9809C0: a copy of the prices.
    SPackagePaymentData GetPaymentData() const;

    // 0x9811F0: service, id, code name, sale tag, the text keys and the icon, then four (int, text)
    // column pairs dropped. Returns the id.
    int ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x981B00: a scrap row of refscrapofpackageitem.txt (data type 41).
    void AddItem(CRefScrapOfPackageItemData* pScrap);
    // 0x980D90: a refpricepolicyofitem.txt row (data type 42): the previous cost, and the cost on the
    // first payment device of the row (a kind-3 device only while no kind-3 price is set).
    void ApplyPaymentData(CRefPricePolicyOfItem* pPrice);

public:
    // +004: compiler padding after the vptr (m_Payment / m_llPreviousCost hold __int64, so the
    // class is 8-aligned and MSVC pads the vfptr to 8); never written.
    SRefPackageItemData                         m_Data;             // +008
    LVector<CRefScrapOfPackageItemData*>::Type  m_vecItems;         // +0BC
    SPackagePaymentData                         m_Payment;          // +0D0 (8-aligned)
    __int64                                     m_llPreviousCost;   // +130
};

C_ASSERT(FIELD_OFFSET(CRefPackageItemData, m_Data)           == 0x008);
C_ASSERT(FIELD_OFFSET(CRefPackageItemData, m_vecItems) == (sizeof(void*) == 8 ? 216 : 0x0BC));
C_ASSERT(FIELD_OFFSET(CRefPackageItemData, m_Payment) == (sizeof(void*) == 8 ? 240 : 0x0D0));
C_ASSERT(FIELD_OFFSET(CRefPackageItemData, m_llPreviousCost) == (sizeof(void*) == 8 ? 336 : 0x130));
C_ASSERT(sizeof(CRefPackageItemData) == (sizeof(void*) == 8 ? 344 : 0x138));
