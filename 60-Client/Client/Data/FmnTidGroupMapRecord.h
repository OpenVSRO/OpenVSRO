#pragma once

// FmnTidGroupMapRecord.h: SFmnTidGroupMapRecord, the type ID group part of CStallNetworkData
// (StallNetworkData.h, +60): one row of fmntidgroupmapdata.txt (which item type IDs make up a
// group of the stall network search). No RTTI; name ours after the file. The file has no header
// line (6 columns: Service, then the 5 Read fills). The group ID is the TidGroupID of the server's
// open market records (CInstanceOpenMarket / CInstanceFleaMarketNetwork); the four bytes are the
// item type IDs 1 .. 4 that CStallNetworkData::ReadTidGroupMap packs into the 16-bit type key.
// The loader 0x952890 files a pointer to this part (GetTidGroupData) under that key.

#include <windows.h>

// SFmnTidGroupMapRecord (0x08)
struct SFmnTidGroupMapRecord
{
    int         nTidGroupID;        // +00 column 2
    BYTE        byTypeID1;          // +04 column 3
    BYTE        byTypeID2;          // +05 column 4
    BYTE        byTypeID3;          // +06 column 5
    BYTE        byTypeID4;          // +07 column 6
};

C_ASSERT(FIELD_OFFSET(SFmnTidGroupMapRecord, byTypeID1) == 0x04);
C_ASSERT(sizeof(SFmnTidGroupMapRecord) == 0x08);
