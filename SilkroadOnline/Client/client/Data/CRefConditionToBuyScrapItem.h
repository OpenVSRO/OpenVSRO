#pragma once

// CRefConditionToBuyScrapItem.h: CRefConditionToBuyScrapItem, one row of the shop
// buy-scrap-condition ref table. No RTTI; struct/member names ours. Created and read by the data
// loader 0x952890 (new 0x9C), filed under the item id Parse returns (CGlobalDataManager map
// +0x3E0). One class per file. Own vftable (0xDE11C8, 1 slot = scalar deleting dtor).

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, BYTE

#include "BSLib/PoolStl.h"          // LWString

// SRefConditionToBuyScrapItem (0x98): record part, placed at the owner+4.
struct SRefConditionToBuyScrapItem
{
    BYTE     abyCond[5];            // +00
    BYTE     _pad05[3];             // +05  alignment
    int      nItemID;              // +08  resolved item id (the key, Parse's return)
    BYTE     byFlag;               // +0C
    BYTE     _pad0D[3];            // +0D  alignment
    int      nValue;              // +10
    int      anParam[4];          // +14
    LWString astrParamDesc[4];    // +24
    int      nID;                 // +94
};

C_ASSERT(sizeof(SRefConditionToBuyScrapItem) == (sizeof(void*) == 8 ? 176 : 0x98));
C_ASSERT(FIELD_OFFSET(SRefConditionToBuyScrapItem, nItemID) == 8);
C_ASSERT(FIELD_OFFSET(SRefConditionToBuyScrapItem, byFlag) == 12);
C_ASSERT(FIELD_OFFSET(SRefConditionToBuyScrapItem, nValue) == 16);
C_ASSERT(FIELD_OFFSET(SRefConditionToBuyScrapItem, anParam) == 20);
C_ASSERT(FIELD_OFFSET(SRefConditionToBuyScrapItem, astrParamDesc) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(FIELD_OFFSET(SRefConditionToBuyScrapItem, nID) == (sizeof(void*) == 8 ? 168 : 0x94));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CRefConditionToBuyScrapItem (vftable 0xDE11C8, 1 slot), size 0x9C.
class CRefConditionToBuyScrapItem
{
public:
    // 0x980250
    CRefConditionToBuyScrapItem();
    // 0x980210 (scalar deleting dtor 0x980280)
    virtual ~CRefConditionToBuyScrapItem();                                     // 0

    // 0x9802A0
    SRefConditionToBuyScrapItem* GetData();
    // 0x980030: id, five condition bytes, an item code name (resolved to an item id), a flag,
    // a value and four param/desc pairs. Returns the resolved item id.
    int Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SRefConditionToBuyScrapItem m_Data;     // +04
};

C_ASSERT(FIELD_OFFSET(CRefConditionToBuyScrapItem, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CRefConditionToBuyScrapItem) == (sizeof(void*) == 8 ? 184 : 0x9C));
