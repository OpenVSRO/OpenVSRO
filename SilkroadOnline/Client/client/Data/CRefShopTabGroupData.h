#pragma once

// CRefShopTabGroupData.h: CRefShopTabGroupData, one row of the shop-tab-group ref table (a named
// group that owns a list of CRefShopTabData tabs). No RTTI; struct/member names ours. Created and
// read by the data loader 0x952890 (new 0x54) at tag case 36, filed under the id ParseRecord returns
// into the CGlobalDataManager group map (+0x368); the per-tab loader (case 37) looks the group up by
// id and calls AddTab for each tab. Companion of the ported CRefShopTabData (Data/CRefShopTabData.h).
// One class per file. Own vftable (0xDE1248, 1 slot = scalar deleting dtor).

#include <windows.h>                // C_ASSERT, FIELD_OFFSET

#include "BSLib/PoolStl.h"          // LWString, LVector<T>::Type

class CRefShopTabData;              // ported (Data/CRefShopTabData.h); stored by pointer (vector element)

// SRefShopTabGroupData (0x50): record part, placed at the owner+4 (GetData() = this+4). Mirrors the
// ported SRefShopTabData shape minus the goods/reference-tab columns.
struct SRefShopTabGroupData
{
    int                             nService;       // +00
    int                             nID;            // +04  (the key, ParseRecord's return)
    LWString                        strCodeName;    // +08
    LWString                        strNameStrID;   // +24  text-table key
    LVector<CRefShopTabData*>::Type vecTabs;        // +40  tabs owned by the manager map, not by us
};

C_ASSERT(sizeof(LVector<CRefShopTabData*>::Type) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(sizeof(SRefShopTabGroupData) == (sizeof(void*) == 8 ? 96 : 0x50));
C_ASSERT(FIELD_OFFSET(SRefShopTabGroupData, strCodeName)  == 8);
C_ASSERT(FIELD_OFFSET(SRefShopTabGroupData, strNameStrID) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(FIELD_OFFSET(SRefShopTabGroupData, vecTabs) == (sizeof(void*) == 8 ? 72 : 0x40));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CRefShopTabGroupData (vftable 0xDE1248, 1 slot), size 0x54.
class CRefShopTabGroupData
{
public:
    // 0x986580
    CRefShopTabGroupData();
    // 0x986020 (scalar deleting dtor 0x9861C0)
    virtual ~CRefShopTabGroupData();                                            // 0

    // 0x9866F0
    SRefShopTabGroupData* GetData();
    // 0x986070: service, id, code name and the name-string key. Returns the id (mirror of
    // CRefShopTabData::Parse minus the reference-tab lookup).
    int ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x9866E0: append a tab pointer to the group (the manager owns the tab's lifetime).
    void AddTab(CRefShopTabData* pTab);

public:
    SRefShopTabGroupData m_Data;    // +04
};

C_ASSERT(FIELD_OFFSET(CRefShopTabGroupData, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CRefShopTabGroupData) == (sizeof(void*) == 8 ? 104 : 0x54));
