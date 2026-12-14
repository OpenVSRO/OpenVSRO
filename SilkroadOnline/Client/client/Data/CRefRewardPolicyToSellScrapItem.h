#pragma once

// CRefRewardPolicyToSellScrapItem.h: CRefRewardPolicyToSellScrapItem, one row of the shop
// sell-scrap reward-policy ref table. No RTTI; struct/member names ours. Created and read by the
// data loader 0x952890 (new 0x94), filed under the id Parse returns (CGlobalDataManager map
// +0x3C8). One class per file. Own vftable (0xDE1208, 1 slot = scalar deleting dtor).

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, BYTE

#include "BSLib/PoolStl.h"          // LWString

// SRefRewardPolicyToSellScrapItem (0x90): record part, placed at the owner+4.
struct SRefRewardPolicyToSellScrapItem
{
    BYTE     byType;                // +00
    int      nValue;                // +04
    int      anParam[4];            // +08
    LWString astrParamDesc[4];      // +18
    int      nID;                   // +88
    int      nPackageID;            // +8C  resolved package id (the key, Parse's return)
};

C_ASSERT(sizeof(SRefRewardPolicyToSellScrapItem) == (sizeof(void*) == 8 ? 160 : 0x90));
C_ASSERT(FIELD_OFFSET(SRefRewardPolicyToSellScrapItem, anParam) == 8);
C_ASSERT(FIELD_OFFSET(SRefRewardPolicyToSellScrapItem, astrParamDesc) == 24);
C_ASSERT(FIELD_OFFSET(SRefRewardPolicyToSellScrapItem, nID) == (sizeof(void*) == 8 ? 152 : 0x88));
C_ASSERT(FIELD_OFFSET(SRefRewardPolicyToSellScrapItem, nPackageID) == (sizeof(void*) == 8 ? 156 : 0x8C));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CRefRewardPolicyToSellScrapItem (vftable 0xDE1208, 1 slot), size 0x94.
class CRefRewardPolicyToSellScrapItem
{
public:
    // 0x982300
    CRefRewardPolicyToSellScrapItem();
    // 0x9822E0 (scalar deleting dtor 0x982330)
    virtual ~CRefRewardPolicyToSellScrapItem();                                 // 0

    // 0x982150: id, a code name resolved through the PACKAGE lookup (quirk: this "scrap" class
    // uses FindPackageByName), type/value and four param/desc pairs. Returns the resolved id.
    int Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SRefRewardPolicyToSellScrapItem m_Data;     // +04
};

C_ASSERT(FIELD_OFFSET(CRefRewardPolicyToSellScrapItem, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CRefRewardPolicyToSellScrapItem) == (sizeof(void*) == 8 ? 168 : 0x94));
