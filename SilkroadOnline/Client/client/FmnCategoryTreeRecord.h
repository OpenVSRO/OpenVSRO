#pragma once

// FmnCategoryTreeRecord.h: SFmnCategoryTreeRecord, the category part of CStallNetworkData
// (StallNetworkData.h, +04): one row of fmncategorytreedata.txt (the item categories of the stall
// network search, "FMN"). No RTTI; name ours after the file. The file has no header line (6
// columns: Service, then the 5 Read fills). Member names ours from the readers: strNameStrID (the
// key) is looked up in the text table (0x8C9BB0) by CNIFOpenMarketSearchWnd 0x5EF320; that window
// lists the rows with dwColumn5 0 first (as the top level) and offers byClassCount classes
// ("UIIT_STT_CLASS", 1 .. byClassCount) for the selected category (0x5ED080; the same code in the
// CIFStallNetwork copy 0x6C1ED0). The two other strings have no reader seen yet (named after
// their columns). Implicit constructor 0x6D5610 (out-of-line copy without caller, in the
// IFStoreForPackage.cpp range); the destructor is inline in CStallNetworkData's.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString

// SFmnCategoryTreeRecord (0x5C)
struct SFmnCategoryTreeRecord
{
    LWString    strColumn2;         // +00 column 2
    LWString    strNameStrID;       // +1C column 3 (the key)
    LWString    strColumn4;         // +38 column 4
    DWORD       dwColumn5;          // +54 column 5 (0: a top level category)
    BYTE        byClassCount;       // +58 column 6
};

C_ASSERT(FIELD_OFFSET(SFmnCategoryTreeRecord, strNameStrID) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(FIELD_OFFSET(SFmnCategoryTreeRecord, strColumn4) == (sizeof(void*) == 8 ? 64 : 0x38));
C_ASSERT(FIELD_OFFSET(SFmnCategoryTreeRecord, dwColumn5) == (sizeof(void*) == 8 ? 96 : 0x54));
C_ASSERT(FIELD_OFFSET(SFmnCategoryTreeRecord, byClassCount) == (sizeof(void*) == 8 ? 100 : 0x58));
C_ASSERT(sizeof(SFmnCategoryTreeRecord) == (sizeof(void*) == 8 ? 104 : 0x5C));
