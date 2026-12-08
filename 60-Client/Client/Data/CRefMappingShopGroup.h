#pragma once

// CRefMappingShopGroup.h: CRefMappingShopGroup, one row of refmappingshopgroup.txt (a shop of a
// shop group). No RTTI, no vtable: class and member names ours. CGlobalDataManager::LoadData
// 0x952890 (data type 53) reads each row into a stack object (constructor 0x980700 and destructor
// 0x980710 are empty) and adds the shop to the group (CRefShopGroupData::AddShop). The record is
// the object itself (GetData 0x980720 returns this). One class per file.

#include <windows.h>                // C_ASSERT, FIELD_OFFSET

class CStringProcessW;
struct STRING_SEPARATORS_W;

class CRefMappingShopGroup
{
public:
    // 0x980720 (inline)
    CRefMappingShopGroup* GetData() { return this; }

    // 0x980730: service, then the group and the shop by code name (an unknown name is
    // dereferenced). Returns the group id.
    WORD ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    int     nService;               // +00
    WORD    wGroupID;               // +04 the shop group (ParseRecord's return)
    WORD    wPad06;                 // +06
    int     nShopID;                // +08 the shop
};

C_ASSERT(FIELD_OFFSET(CRefMappingShopGroup, wGroupID) == 0x04);
C_ASSERT(FIELD_OFFSET(CRefMappingShopGroup, nShopID)  == 0x08);
C_ASSERT(sizeof(CRefMappingShopGroup) == 0x0C);
