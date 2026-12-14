#pragma once

// CRefConditionToSellPackageItem.h: CRefConditionToSellPackageItem, one row of the shop
// sell-package-condition ref table. No RTTI; struct/member names ours. Created and read by the
// data loader 0x952890 (new 0x94), filed under the package id Parse returns (CGlobalDataManager
// map +0x3D4). One class per file. Own vftable (0xDE11D0, 1 slot = scalar deleting dtor).

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, BYTE

#include "BSLib/PoolStl.h"          // LWString

// SRefConditionToSellPackageItem (0x90): record part, placed at the owner+4.
struct SRefConditionToSellPackageItem
{
    BYTE     byType;                // +00
    int      nValue;                // +04
    int      anParam[4];            // +08
    LWString astrParamDesc[4];      // +18
    int      nID;                   // +88
    int      nPackageID;            // +8C  resolved package id (the key, Parse's return)
};

C_ASSERT(sizeof(SRefConditionToSellPackageItem) == (sizeof(void*) == 8 ? 160 : 0x90));
C_ASSERT(FIELD_OFFSET(SRefConditionToSellPackageItem, anParam) == 8);
C_ASSERT(FIELD_OFFSET(SRefConditionToSellPackageItem, astrParamDesc) == 24);
C_ASSERT(FIELD_OFFSET(SRefConditionToSellPackageItem, nID) == (sizeof(void*) == 8 ? 152 : 0x88));
C_ASSERT(FIELD_OFFSET(SRefConditionToSellPackageItem, nPackageID) == (sizeof(void*) == 8 ? 156 : 0x8C));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CRefConditionToSellPackageItem (vftable 0xDE11D0, 1 slot), size 0x94.
class CRefConditionToSellPackageItem
{
public:
    // 0x980460
    CRefConditionToSellPackageItem();
    // 0x980440 (scalar deleting dtor 0x980490)
    virtual ~CRefConditionToSellPackageItem();                                  // 0

    // 0x9802B0: id, package code name (resolved to a package id), type/value and four param/desc
    // pairs. Returns the resolved package id.
    int Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SRefConditionToSellPackageItem m_Data;  // +04
};

C_ASSERT(FIELD_OFFSET(CRefConditionToSellPackageItem, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CRefConditionToSellPackageItem) == (sizeof(void*) == 8 ? 168 : 0x94));
