#pragma once

// CRefRewardPolicyToSellPackageItem.h: CRefRewardPolicyToSellPackageItem, one row of the shop
// sell-package reward-policy ref table. No RTTI; struct/member names ours. Created and read by the
// data loader 0x952890 (new 0x94), filed under the package id Parse returns (CGlobalDataManager
// map +0x3B0). One class per file. Own vftable (0xDE1200, 1 slot = scalar deleting dtor).

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, BYTE

#include "BSLib/PoolStl.h"          // LWString

// SRefRewardPolicyToSellPackageItem (0x90): record part, placed at the owner+4.
struct SRefRewardPolicyToSellPackageItem
{
    BYTE     byType;                // +00
    int      nValue;                // +04
    int      anParam[4];            // +08
    LWString astrParamDesc[4];      // +18
    int      nID;                   // +88
    int      nPackageID;            // +8C  resolved package id (the key, Parse's return)
};

C_ASSERT(sizeof(SRefRewardPolicyToSellPackageItem) == (sizeof(void*) == 8 ? 160 : 0x90));
C_ASSERT(FIELD_OFFSET(SRefRewardPolicyToSellPackageItem, anParam) == 8);
C_ASSERT(FIELD_OFFSET(SRefRewardPolicyToSellPackageItem, astrParamDesc) == 24);
C_ASSERT(FIELD_OFFSET(SRefRewardPolicyToSellPackageItem, nID) == (sizeof(void*) == 8 ? 152 : 0x88));
C_ASSERT(FIELD_OFFSET(SRefRewardPolicyToSellPackageItem, nPackageID) == (sizeof(void*) == 8 ? 156 : 0x8C));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CRefRewardPolicyToSellPackageItem (vftable 0xDE1200, 1 slot), size 0x94.
class CRefRewardPolicyToSellPackageItem
{
public:
    // 0x9820F0
    CRefRewardPolicyToSellPackageItem();
    // 0x9820D0 (scalar deleting dtor 0x982120)
    virtual ~CRefRewardPolicyToSellPackageItem();                               // 0

    // 0x982140
    SRefRewardPolicyToSellPackageItem* GetData();
    // 0x981F40: id, package code name (resolved to a package id), type/value and four param/desc
    // pairs. Returns the resolved package id.
    int Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SRefRewardPolicyToSellPackageItem m_Data;   // +04
};

C_ASSERT(FIELD_OFFSET(CRefRewardPolicyToSellPackageItem, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CRefRewardPolicyToSellPackageItem) == (sizeof(void*) == 8 ? 168 : 0x94));
