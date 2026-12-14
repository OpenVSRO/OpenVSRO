#pragma once

// CRefShopdata.h: CRefShopdata, one row of refshop.txt (a shop: its code name and the tab groups
// of refmappingshopwithtab.txt). RTTI .?AVCRefShopdata@@, vftable 0xDE1218 (1 slot = scalar
// deleting dtor 0x983140). No base class. Created by CGlobalDataManager::LoadData 0x952890 (data
// type 35, new 0x48) and filed under its id (CGlobalDataManager +0x35C); refshopgroup's mapping
// (data type 53) adds it to its shop group. One class per file.

#include <windows.h>                // C_ASSERT, FIELD_OFFSET

#include "BSLib/PoolStl.h"          // LWString, LVector<T>::Type

class CRefShopTabGroupData;         // Data/CRefShopTabGroupData.h (owned by the manager map)
class CStringProcessW;
struct STRING_SEPARATORS_W;

// SRefShopData (0x44): the record part, at the owner+4 (GetData 0x982750).
struct SRefShopData
{
    int                                     nService;       // +00
    int                                     nID;            // +04 (ParseRecord's return)
    LWString                                strCodeName;    // +08
    LVector<CRefShopTabGroupData*>::Type    vecTabGroups;   // +24 (AddTabGroup; accessor 0x982760)
    LVector<DWORD>::Type                    vec34;          // +34 no writer or reader in the binary
};

C_ASSERT(FIELD_OFFSET(SRefShopData, strCodeName)  == 0x08);
C_ASSERT(FIELD_OFFSET(SRefShopData, vecTabGroups) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(FIELD_OFFSET(SRefShopData, vec34) == (sizeof(void*) == 8 ? 64 : 0x34));
C_ASSERT(sizeof(SRefShopData) == (sizeof(void*) == 8 ? 88 : 0x44));

class CRefShopdata
{
public:
    // 0x983890: the string and both vectors empty (nService / nID are left to ParseRecord).
    CRefShopdata();
    // 0x982F70 (scalar deleting dtor 0x983140): the tab groups are not deleted (the manager owns
    // them).
    virtual ~CRefShopdata();                                                   // 0

    // 0x982750 (inline)
    SRefShopData* GetData() { return &m_Data; }
    // 0x982760 (inline)
    LVector<CRefShopTabGroupData*>::Type* GetTabGroups() { return &m_Data.vecTabGroups; }

    // 0x983000: service, id, code name, then four (int, text) column pairs dropped. Returns the id.
    int ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x983A60: a tab group of refmappingshopwithtab.txt (data type 38).
    void AddTabGroup(CRefShopTabGroupData* pTabGroup);

public:
    SRefShopData m_Data;            // +04
};

C_ASSERT(sizeof(CRefShopdata) == (sizeof(void*) == 8 ? 96 : 0x48));
