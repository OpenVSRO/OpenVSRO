#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LMap

// SPMLTableInfo: the layout counters of one <table> of a PML document (the value of
// __PML_DATA_OUTPUT::m_mapTables; 0x14 bytes, no vptr, no RTTI, name ours). CPMLParser::ProcessTableTag
// (0x9B5EE0) creates it for an opening <table>, ProcessTableRow (0x9B4C90) and ProcessTableCell
// (0x9B4D60) count the rows and cells, CPMLLayer::ComputeTableLayout (0x9AE050) reads it back.
struct SPMLTableInfo
{
    // 0x9B5560
    SPMLTableInfo();

    DWORD                    dwTagId;        // +0x00 text-node id of the <table> tag
    short                    nColumnCount;   // +0x04 the most cells of any row so far
    short                    nCurrentRow;    // +0x06 -1 before the first <tr>; each <tr> steps it
    LMap<short, short>::Type mapRowCells;    // +0x08 row -> cells in that row (colspan/rowspan included)
};

C_ASSERT(offsetof(SPMLTableInfo, nColumnCount) == 0x04);
C_ASSERT(offsetof(SPMLTableInfo, nCurrentRow)  == 0x06);
C_ASSERT(offsetof(SPMLTableInfo, mapRowCells)  == 0x08);
C_ASSERT(sizeof(SPMLTableInfo) == (sizeof(void*) == 8 ? 24 : 0x14));
