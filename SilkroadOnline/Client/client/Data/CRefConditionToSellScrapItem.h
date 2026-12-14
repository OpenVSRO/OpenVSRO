#pragma once

// CRefConditionToSellScrapItem.h: CRefConditionToSellScrapItem, one row of the shop
// sell-scrap-condition ref table. No RTTI; struct/member names ours. Created and read by the data
// loader 0x952890 (new 0xA0), filed under the item id Parse returns (CGlobalDataManager map
// +0x3EC). One class per file. Own vftable (0xDE11D8, 1 slot = scalar deleting dtor).

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, BYTE, DWORD

#include "BSLib/PoolStl.h"          // LWString

// SRefConditionToSellScrapItem (0x9C): record part, placed at the owner+4.
struct SRefConditionToSellScrapItem
{
    BYTE     byType;                // +00
    int      nValue;                // +04
    int      anParam[4];            // +08
    LWString astrParamDesc[4];      // +18
    BYTE     abyCond[5];            // +88
    BYTE     _pad8D[3];             // +8D  alignment
    DWORD    dwUnused90;            // +90  never written (quirk)
    int      nID;                  // +94
    int      nItemID;              // +98  resolved item id (the key, Parse's return)
};

C_ASSERT(sizeof(SRefConditionToSellScrapItem) == (sizeof(void*) == 8 ? 176 : 0x9C));
C_ASSERT(FIELD_OFFSET(SRefConditionToSellScrapItem, anParam) == 8);
C_ASSERT(FIELD_OFFSET(SRefConditionToSellScrapItem, astrParamDesc) == 24);
C_ASSERT(FIELD_OFFSET(SRefConditionToSellScrapItem, abyCond) == (sizeof(void*) == 8 ? 152 : 0x88));
C_ASSERT(FIELD_OFFSET(SRefConditionToSellScrapItem, dwUnused90) == (sizeof(void*) == 8 ? 160 : 0x90));
C_ASSERT(FIELD_OFFSET(SRefConditionToSellScrapItem, nID) == (sizeof(void*) == 8 ? 164 : 0x94));
C_ASSERT(FIELD_OFFSET(SRefConditionToSellScrapItem, nItemID) == (sizeof(void*) == 8 ? 168 : 0x98));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CRefConditionToSellScrapItem (vftable 0xDE11D8, 1 slot), size 0xA0.
class CRefConditionToSellScrapItem
{
public:
    // 0x9806B0
    CRefConditionToSellScrapItem();
    // 0x980690 (scalar deleting dtor 0x9806E0)
    virtual ~CRefConditionToSellScrapItem();                                    // 0

    // 0x9804B0: id, five condition bytes, an item code name (resolved to an item id), type/value
    // and four param/desc pairs. Returns the resolved item id.
    int Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SRefConditionToSellScrapItem m_Data;    // +04
};

C_ASSERT(FIELD_OFFSET(CRefConditionToSellScrapItem, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CRefConditionToSellScrapItem) == (sizeof(void*) == 8 ? 184 : 0xA0));
