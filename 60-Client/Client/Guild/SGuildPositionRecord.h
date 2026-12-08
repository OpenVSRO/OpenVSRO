#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SGuildPositionRecord: the value of CCharacterDependentData::m_mapGuildPositions (operator new 0x24,
// keyed by the member name; built by SetGuildPositionValue 0x998340, dead in the original).
// RankGuildPositions (0x99C5B0) ranks the records by dwValue.
struct SGuildPositionRecord
{
    LWString strName;        // +0x00 the member name (the map key)
    BYTE     byRank;         // +0x1C RankGuildPositions: 1-based, equal values share a rank
    BYTE     abyReserved1D[3];
    DWORD    dwValue;        // +0x20 the ranking key (ascending)
};
C_ASSERT(sizeof(SGuildPositionRecord) == 0x24);
C_ASSERT(offsetof(SGuildPositionRecord, byRank)  == 0x1C);
C_ASSERT(offsetof(SGuildPositionRecord, dwValue) == 0x20);
