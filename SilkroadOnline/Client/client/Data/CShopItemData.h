#pragma once

// CShopItemData.h: CShopItemData, one row of shopitemdata.txt (the old shop's goods: the tab of the
// item, the item and its plus value) plus the CSOItem built from it for the shop window. RTTI
// .?AVCShopItemData@@, vftable 0xDDFA70 (1 slot = scalar deleting dtor 0x95F000). No base class.
// Created by CGlobalDataManager::LoadData 0x952890 (data type 17, new 0x28), read by ParseRecord,
// its item built by InitializeItem and filed in the list of its tab (CGlobalDataManager +0x32C).
// One class per file.

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, DWORD

class CSOItem;                      // CSOItem.h
class CStringProcessW;
struct STRING_SEPARATORS_W;

// SShopItemData (0x20): the record part, at the owner+8 (GetData 0x95EF80). Eight int columns
// after the service column; the seven columns after them are read and dropped.
struct SShopItemData
{
    int     nTabID;             // +00 the shop tab of the item (the key of the tab lists)
    DWORD   dwRefItemID;        // +04 the item (ParseRecord's return)
    int     anValue08[5];       // +08 .. +1B  read, no ported reader
    int     nOptLevel;          // +1C the plus value of the shop item (low byte used)
};

C_ASSERT(FIELD_OFFSET(SShopItemData, dwRefItemID) == 0x04);
C_ASSERT(FIELD_OFFSET(SShopItemData, nOptLevel)   == 0x1C);
C_ASSERT(sizeof(SShopItemData) == 0x20);

class CShopItemData
{
public:
    // 0x95EE40: a new CSOItem (MemCacheAlloc(0x1D0) + its ctor 0x8BEF90).
    CShopItemData();
    // 0x95EEB0 (scalar deleting dtor 0x95F000): deletes the CSOItem (its deleting destructor, slot 2).
    virtual ~CShopItemData();                                                  // 0

    // 0x95EF80 (inline)
    SShopItemData* GetData() { return &m_Data; }
    // 0x95EFF0 (inline; CMallItemData::GetReferencedShopValue)
    CSOItem* GetItem() { return m_pItem; }

    // 0x95EEE0: the eight columns, then seven dropped columns. Returns dwRefItemID.
    DWORD ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x95EF90: the CSOItem takes the item, its plus value, the stat rolls of its TypeID and the
    // record's +0x1C0 column (the stack size) as its quantity; it is marked valid.
    void InitializeItem();

private:
    CSOItem*        m_pItem;        // +04 owned
    SShopItemData   m_Data;         // +08
};

C_ASSERT(sizeof(CShopItemData) == (sizeof(void*) == 8 ? 48 : 0x28));
