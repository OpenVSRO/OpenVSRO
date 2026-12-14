#pragma once

// CShopData.h: CShopData, one row of shopdata.txt (a store / NPC shop: id, code name, up to 10 tab
// ids ...). Created and read by the data loader 0x952890 (GlobalDataManager.cpp, case 14): new(0xDC)
// -> ctor 0x95EAF0 -> Read 0x95E5F0 (returns the ID) -> LinkTabs 0x95E790, then inserted into the
// shop map at CGlobalDataManager+0x308 keyed by ID. One class per file.

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, DWORD

#include "BSLib/PoolStl.h"          // LWString, LMap<K,V>::Type, LList<T>::Type

// SShopDataRecord (0xA4): the data part of CShopData (the shopdata.txt columns). No RTTI; the struct
// name and the unproven member names are ours. Written field by field by Read 0x95E5F0; its implicit
// destructor is the helper 0x95E530 (the 4 inlined ~LWString in reverse order). Read order by dword
// index: [14]=nID, [15]=strCodeName, [22]=strField20, [29]=nField3C, [30]=nField40, [31..40]=anTabID,
// [41]=strField6C, [48]=strField88.
struct SShopDataRecord
{
    int      nID;               // +00  the shop id (map key)
    LWString strCodeName;       // +04  code name column
    LWString strField20;        // +20  name unproven (shopdata.txt column)
    int      nField3C;          // +3C  name unproven
    int      nField40;          // +40  name unproven
    int      anTabID[10];       // +44  up to 10 CShopTabData ids (0 = empty slot)
    LWString strField6C;        // +6C  name unproven
    LWString strField88;        // +88  name unproven
};

C_ASSERT(sizeof(SShopDataRecord) == (sizeof(void*) == 8 ? 184 : 0xA4));
C_ASSERT(FIELD_OFFSET(SShopDataRecord, strCodeName) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(SShopDataRecord, strField20) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(FIELD_OFFSET(SShopDataRecord, nField3C) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(FIELD_OFFSET(SShopDataRecord, nField40) == (sizeof(void*) == 8 ? 76 : 0x40));
C_ASSERT(FIELD_OFFSET(SShopDataRecord, anTabID) == (sizeof(void*) == 8 ? 80 : 0x44));
C_ASSERT(FIELD_OFFSET(SShopDataRecord, strField6C) == (sizeof(void*) == 8 ? 120 : 0x6C));
C_ASSERT(FIELD_OFFSET(SShopDataRecord, strField88) == (sizeof(void*) == 8 ? 152 : 0x88));

// CShopData (vftable 0xDDFA60, 1 slot: scalar deleting dtor 0x95EC20), size 0xDC. No base class.
class CStringProcessW;
struct STRING_SEPARATORS_W;

class CShopData
{
public:
    // The tabs of this shop grouped by tab group number: map[tab group] -> list of tab ids. Only ids
    // are stored, not CShopTabData pointers. LinkTabs 0x95E790 fills it; this file only tears it down.
    // The list OBJECT is raw-allocated by LinkTabs (operator new(0xC) / malloc, not the pool) and so is
    // freed with free() in the destructor; the list NODES are pooled and freed by the list's own dtor.
    typedef LList<int>::Type              TabIdList;
    typedef LMap<DWORD, TabIdList*>::Type TabsByGroupMap;

    // 0x95EAF0
    CShopData();
    // 0x95E950 (scalar deleting dtor 0x95EC20, vtable slot 0)
    virtual ~CShopData();                                               // slot 0

    // 0x95E5F0: one row of shopdata.txt into m_Data (the id, the code name, the second name, the two
    // unproven numbers, the ten tab ids, the two last names); returns the shop ID.
    int Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x95E790 (`cdecl`, the shop in ecx): group the shop's tabs that have shop items by the tab's group number
    // into m_mapTabsByGroup (the lists are created on the first tab of a group).
    void LinkTabs();

public:
    TabsByGroupMap  m_mapTabsByGroup;   // +04 (0x0C)
    // +10..0x37: zeroed by the ctor but never read (looks like a misplaced anTabID init). Dead block.
    DWORD           m_adwUnused[10];    // +10 (0x28)
    SShopDataRecord m_Data;             // +38 (0xA4)
};

C_ASSERT(FIELD_OFFSET(CShopData, m_mapTabsByGroup) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(CShopData, m_adwUnused) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(FIELD_OFFSET(CShopData, m_Data) == (sizeof(void*) == 8 ? 64 : 0x38));
C_ASSERT(sizeof(CShopData) == (sizeof(void*) == 8 ? 248 : 0xDC));
