#pragma once

// TeleportData.h: CTeleportData, one row of teleportdata.txt ("1 1 GATE_CH 2094 SN_ZONE_22001
// 25000 969 0 1369 150 1 0 1") and the links that leave from it. Obj TeleportData.cpp
// (0x976790..0x976D70; the C4 range started at 0x976AC0). Created and read by the data loader
// 0x952890 (GlobalDataManager.cpp, data type 18); the loader of teleportlink.txt (data type 19)
// adds each link to its owner teleport through AddLink.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LMap, LList
// TeleportRecord.h: STeleportRecord, the data part of CTeleportData (TeleportData.h). No RTTI;
// name ours, member names after the teleportdata.txt columns as the server's _RefTeleport names
// them. Implicit constructor 0x9767C0 (COMDAT, no caller), destructor 0x9767E0 (out of line).



// STeleportRecord (0x54)
struct STeleportRecord
{
    int         nID;                // +00 1
    LWString    strCodeName;        // +04 GATE_CH
    int         nAssocRefObjID;     // +20 2094 (the gate / NPC object)
    LWString    strZoneName;        // +24 SN_ZONE_22001 (text table key)
    WORD        wGenRegionID;       // +40 25000
    int         nGenPosX;           // +44 969
    int         nGenPosY;           // +48 0
    int         nGenPosZ;           // +4C 1369
    int         nGenAreaRadius;     // +50 150
};

C_ASSERT(FIELD_OFFSET(STeleportRecord, wGenRegionID) == (sizeof(void*) == 8 ? 80 : 0x40));
C_ASSERT(sizeof(STeleportRecord) == (sizeof(void*) == 8 ? 104 : 0x54));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CTeleportData (vftable 0xDE1090, 1 slot), size 0x74.
class CTeleportData
{
public:
    // 0x976B90
    CTeleportData();
    // 0x976AC0 (scalar deleting dtor 0x976C40)
    virtual ~CTeleportData();                                                  // 0

    // 0x976790
    STeleportRecord* GetData();
    // 0x9767A0
    LMap<DWORD, DWORD>::Type* GetLinkTargets();
    // 0x9767B0
    DWORD GetLinkCount();
    // 0x976840: the columns after the Service column the loader reads first (pLine: the row,
    // pSeparators: the loader's tab set). Returns the ID column.
    int Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x9769C0 (loader of teleportlink.txt): link number m_dwLinkCount goes to dwTargetID; nLinkKey
    // is the loader's key of the CTeleportLink row.
    void AddLink(DWORD dwTargetID, int nLinkKey);
    // 0x976A30: the link key added nIndex-th, -1 when there are fewer links.
    int GetLinkKey(int nIndex);
    // 0x976A80 (no caller): the target of link dwIndex (an unknown index fails the checked
    // iterator of the map).
    DWORD GetLinkTarget(DWORD dwIndex);

public:
    DWORD                       m_dwLinkCount;      // +04
    STeleportRecord             m_Data;             // +08
    LMap<DWORD, DWORD>::Type    m_mapLinkTarget;    // +5C link number -> target teleport ID
    LList<int>::Type            m_listLinkKey;      // +68 link keys in AddLink order
};

C_ASSERT(FIELD_OFFSET(CTeleportData, m_mapLinkTarget) == (sizeof(void*) == 8 ? 120 : 0x5C));
C_ASSERT(sizeof(CTeleportData) == (sizeof(void*) == 8 ? 152 : 0x74));
