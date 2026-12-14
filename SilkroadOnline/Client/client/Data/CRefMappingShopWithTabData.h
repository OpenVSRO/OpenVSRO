#pragma once

// CRefMappingShopWithTabData.h: CRefMappingShopWithTabData, one row of the shop<->tab mapping ref
// table. No RTTI; struct/member names ours. The data loader 0x952890 builds one on the stack
// (never heap-allocated), calls Parse, then uses the resolved ids to link the tab onto the shop
// (CRefShopdata::AddTab 0x983A60) and drops it. One class per file. Own vftable (0xDE11E0, 1 slot
// = scalar deleting dtor).

#include <windows.h>                // C_ASSERT, FIELD_OFFSET

// SRefMappingShopWithTabData (0x0C): record part, placed at the owner+4.
struct SRefMappingShopWithTabData
{
    int nID;                        // +00
    int nShopID;                    // +04  resolved shop id (the key, Parse's return)
    int nTabID;                     // +08  resolved tab id
};

C_ASSERT(sizeof(SRefMappingShopWithTabData) == 0x0C);
C_ASSERT(FIELD_OFFSET(SRefMappingShopWithTabData, nShopID) == 0x04);
C_ASSERT(FIELD_OFFSET(SRefMappingShopWithTabData, nTabID) == 0x08);

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CRefMappingShopWithTabData (vftable 0xDE11E0, 1 slot), size 0x10.
class CRefMappingShopWithTabData
{
public:
    // 0x980840
    CRefMappingShopWithTabData();
    // 0x980850 (scalar deleting dtor 0x980870)
    virtual ~CRefMappingShopWithTabData();                                      // 0

    // 0x980860
    SRefMappingShopWithTabData* GetData();
    // 0x980890: id, a shop code name (resolved to a shop id) and a tab code name (resolved to a
    // tab id). Returns the resolved shop id.
    int Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SRefMappingShopWithTabData m_Data;      // +04
};

C_ASSERT(FIELD_OFFSET(CRefMappingShopWithTabData, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CRefMappingShopWithTabData) == (sizeof(void*) == 8 ? 24 : 0x10));
