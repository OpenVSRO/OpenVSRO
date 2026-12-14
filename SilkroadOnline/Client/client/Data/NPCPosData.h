#pragma once

// NPCPosData.h: CNPCPosData, one row of npcpos.txt (the place of an NPC for the world map and
// the minimap). Obj NPCPosData.cpp (0x97B840..0x97B920). Created and read by the data loader
// 0x952890 (GlobalDataManager.cpp, data type 29: new 0x20), which files it under the ID Read
// returns (map at CGlobalDataManager +0x488, lookup with the place 0x938260 for CNIFWorldMap /
// CIFWorldMap / CIFMinimap: they take the region and the position x / z (/ 10) of the place).
// npcpos.txt has no header line (5 columns: ID, region, x, y, z); names ours. The place is the
// shared NavPlace (NavMesh_new\RegionID.h): the users pass &m_Place to the region manager
// (0x9ECFD0) and the region / position to 0x9D5520; Read fills only the region and the
// position (the cell / mesh members stay 0, the WORD +0A is not initialised).

#include <windows.h>

#include "NavMesh_new/RegionID.h"      // NavPlace

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CNPCPosData (vftable 0xDE1144, 1 slot), size 0x20.
class CNPCPosData
{
public:
    // 0x97B8D0
    CNPCPosData();
    // 0x97B840 (scalar deleting dtor 0x97B900)
    virtual ~CNPCPosData();                                                     // 0

    // 0x97B8B0
    NavPlace* GetPlace();
    // 0x97B8C0 (no caller)
    DWORD GetID();
    // 0x97B850: ID, region (WORD), x, y, z (pSeparators unused). Returns the ID.
    DWORD Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    DWORD       m_dwID;         // +04 column 1 (the key)
    NavPlace    m_Place;        // +08 region (column 2) at +10, position (columns 3..5) at +14
};

C_ASSERT(FIELD_OFFSET(CNPCPosData, m_Place) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(sizeof(CNPCPosData) == (sizeof(void*) == 8 ? 48 : 0x20));
