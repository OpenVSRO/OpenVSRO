#pragma once

#include <windows.h>

// SRecordFileLocation: where one row of a seekable data table (characterdata / skilldataenc /
// itemdata) lies in its still-open file, so that CGlobalDataManager reads the row only when the
// record is first needed (LoadRecordOnDemand 0x93EF10). Built by CGlobalDataManager::LoadData
// (0x952890, pair constructor 0x8CC4B0) for data types 5 / 1 / 2. Name ours (no RTTI).
struct SRecordFileLocation
{
    HANDLE  hFile;      // +00 the table file (kept open by LoadData; INVALID_HANDLE_VALUE otherwise)
    int     nOffset;    // +04 byte offset of the row in the text after the byte-order mark
    int     nSize;      // +08 byte length of the row
};

C_ASSERT(sizeof(SRecordFileLocation) == 0x0C);
