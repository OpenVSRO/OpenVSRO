#pragma once

// CTeleportBuilding.h: a static ref-object row of the teleport-building object table (gates /
// buildings), sibling of CCharacterData / CItemData. Created and parsed by CGlobalDataManager::
// LoadData (0x952890, case 20). RTTI .?AVCTeleportBuilding@@, vftable 0xDE1088 (1 slot). Obj in
// CTeleportBuilding.cpp (ctor 0x976770, dtor body 0x9766F0, deleting dtor 0x976740, Parse 0x976700).

#include <windows.h>

#include "client/Data/SObjectDefinition.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// The record embedded in CTeleportBuilding: the shared SObjectDefinition base plus one extra column.
struct STeleportBuildingRecord : public SObjectDefinition
{
    DWORD dwTeleportParam;      // +1C0 single extra column; not initialised by the ctor (garbage
                                //      until Parse), no consumer reads it
};

C_ASSERT(FIELD_OFFSET(STeleportBuildingRecord, dwTeleportParam) == (sizeof(void*) == 8 ? 504 : 0x1C0));
C_ASSERT(sizeof(STeleportBuildingRecord) == (sizeof(void*) == 8 ? 512 : 0x1C8));

class CTeleportBuilding
{
public:
    // 0x976770
    CTeleportBuilding();
    // 0x9766F0 (scalar deleting dtor 0x976740)
    virtual ~CTeleportBuilding();                                              // 0

    // 0x976730 (inline)
    STeleportBuildingRecord* GetRecord() { return &m_record; }

    // 0x976700: reads the shared columns then the one extension column (the caller takes the ID
    // from the record).
    void Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    // +04: compiler padding after the vptr (the record holds __int64 members, so the class is
    // 8-aligned and MSVC pads the vfptr to 8); never written.
    STeleportBuildingRecord   m_record;     // +08
};

C_ASSERT(FIELD_OFFSET(CTeleportBuilding, m_record) == 0x08);
C_ASSERT(sizeof(CTeleportBuilding) == (sizeof(void*) == 8 ? 520 : 0x1D0));
