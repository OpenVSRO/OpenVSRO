#pragma once

// CRefTreatItemOfShop.h: CRefTreatItemOfShop, one row of the shop treat-item ref table. No RTTI;
// struct/member names ours. Created and read by the data loader 0x952890 (new 0xA4), filed under
// the item id Parse returns (CGlobalDataManager map +0x3A4). One class per file. Own vftable
// (0xDE1250, 1 slot = scalar deleting dtor).

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, BYTE, DWORD

#include "BSLib/PoolStl.h"          // LWString

// SRefTreatItemOfShop (0xA0): record part, placed at the owner+4.
struct SRefTreatItemOfShop
{
    DWORD    dwUnused00;            // +00  never written (quirk)
    int      nValue;                // +04
    int      anParam[4];            // +08
    LWString astrParamDesc[4];      // +18
    BYTE     abyCond[5];            // +88
    BYTE     _pad8D[3];             // +8D  alignment
    int      nItemID;              // +90  resolved item id (the key, Parse's return)
    int      nID;                  // +94
    int      nShopID;              // +98  resolved shop id
    BYTE     byFlag;               // +9C
    BYTE     _pad9D[3];            // +9D  alignment
};

C_ASSERT(sizeof(SRefTreatItemOfShop) == (sizeof(void*) == 8 ? 176 : 0xA0));
C_ASSERT(FIELD_OFFSET(SRefTreatItemOfShop, nValue) == 0x04);
C_ASSERT(FIELD_OFFSET(SRefTreatItemOfShop, anParam) == 0x08);
C_ASSERT(FIELD_OFFSET(SRefTreatItemOfShop, astrParamDesc) == 0x18);
C_ASSERT(FIELD_OFFSET(SRefTreatItemOfShop, abyCond) == (sizeof(void*) == 8 ? 152 : 0x88));
C_ASSERT(FIELD_OFFSET(SRefTreatItemOfShop, nItemID) == (sizeof(void*) == 8 ? 160 : 0x90));
C_ASSERT(FIELD_OFFSET(SRefTreatItemOfShop, nID) == (sizeof(void*) == 8 ? 164 : 0x94));
C_ASSERT(FIELD_OFFSET(SRefTreatItemOfShop, nShopID) == (sizeof(void*) == 8 ? 168 : 0x98));
C_ASSERT(FIELD_OFFSET(SRefTreatItemOfShop, byFlag) == (sizeof(void*) == 8 ? 172 : 0x9C));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CRefTreatItemOfShop (vftable 0xDE1250, 1 slot), size 0xA4.
class CRefTreatItemOfShop
{
public:
    // 0x986940
    CRefTreatItemOfShop();
    // 0x986920 (scalar deleting dtor 0x986970)
    virtual ~CRefTreatItemOfShop();                                             // 0

    // 0x986700: id, a shop code name (resolved to a shop id), five condition bytes, an item code
    // name (resolved to an item id), a flag, a value and four param/desc pairs. Returns the item id.
    int Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SRefTreatItemOfShop m_Data;     // +04
};

C_ASSERT(FIELD_OFFSET(CRefTreatItemOfShop, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CRefTreatItemOfShop) == (sizeof(void*) == 8 ? 184 : 0xA4));
