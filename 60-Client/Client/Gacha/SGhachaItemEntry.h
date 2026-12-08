#pragma once

#include <windows.h>

// SGhachaItemEntry: one item set of a gacha NPC as CGlobalDataManager::LoadData (0x952890, the pass
// after gachanpcmap.txt) copies it out of a CGhachaItemSetData (the getters 0x7422B0 / 0x7422C0 /
// 0x7422D0) into the per-NPC list of the map at +0x514. No vptr, name ours.
struct SGhachaItemEntry
{
    DWORD   dwToken;        // CGhachaItemSetData::m_token08
    DWORD   dwValue14;      // CGhachaItemSetData::m_dword14
    DWORD   dwValue10;      // CGhachaItemSetData::m_dword10
};

C_ASSERT(sizeof(SGhachaItemEntry) == 0x0C);
