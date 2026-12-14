#pragma once

// StallNetworkData.h: CStallNetworkData, the data of the stall network search ("FMN" files): one
// object holds a row of fmncategorytreedata.txt (+04) or of fmntidgroupmapdata.txt (+60). Obj
// StallNetworkData.cpp (0x6D5500..0x6D58D0; GetCategoryData / GetTidGroupData / ReadTidGroupMap
// lie before the files.tsv start 0x6D56C0). Created by the data loader 0x952890
// (GlobalDataManager.cpp, new 0x68 for both): data type 33 (category tree; rows with Service 0
// skipped) files the object under the string ReadCategoryTree returns; data type 34 (type ID
// groups) files only the pointer GetTidGroupData returns under the type key ReadTidGroupMap
// returns (the object itself is never deleted).

#include <windows.h>

#include "BSLib/PoolStl.h"                  // LWString
#include "client/FmnCategoryTreeRecord.h"
#include "client/FmnTidGroupMapRecord.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CStallNetworkData (vftable 0xDA8E8C, 1 slot), size 0x68.
class CStallNetworkData
{
public:
    // 0x6D56D0 (the strings only; the numbers are not set)
    CStallNetworkData();
    // 0x6D56C0 (scalar deleting dtor 0x6D5700)
    virtual ~CStallNetworkData();                                               // 0

    // 0x6D5500 (CNIFOpenMarketSearchWnd, CIFStallNetwork ...: an ICF-shared "return this + 4", 18
    // callers)
    SFmnCategoryTreeRecord* GetCategoryData();
    // 0x6D5510 (the loader)
    SFmnTidGroupMapRecord* GetTidGroupData();
    // 0x6D5720: the 3 strings (each through one token string), the DWORD and the byte. Returns a
    // copy of strNameStrID (the key).
    LWString ReadCategoryTree(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x6D5570: the group ID and the type IDs 1 .. 4 (pSeparators unused). Returns the type key
    // (type ID 1 at bit 2, 2 at bit 5, 3 at bit 7, 4 at bit 11; the low two bits 0).
    WORD ReadTidGroupMap(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SFmnCategoryTreeRecord  m_Category;     // +04
    SFmnTidGroupMapRecord   m_TidGroup;     // +60
};

C_ASSERT(FIELD_OFFSET(CStallNetworkData, m_Category) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(CStallNetworkData, m_TidGroup) == (sizeof(void*) == 8 ? 112 : 0x60));
C_ASSERT(sizeof(CStallNetworkData) == (sizeof(void*) == 8 ? 120 : 0x68));
