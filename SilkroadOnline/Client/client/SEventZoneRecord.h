#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

#include "BSLib/PoolStl.h"   // LWString

class CStringProcessW;
struct STRING_SEPARATORS_W;
struct SNavCallBack;         // NavMesh_new/RegionManagerBody.h

// SEventZoneRecord: one row of eventzonedata.txt (data type 55 of CGlobalDataManager::LoadData:
// operator new(0xE0), ctor 0x750190 -> 0x750050, Read 0x7501A0; destructor 0x7500D0 via 0x750180),
// filed by its ID in CGlobalDataManager's map at +0x554 and by astrText50[1] in the multimaps
// +0x560 (all), +0x56C (BARRICADE) and +0x578 (HEADQUARTERS). CGlobalDataManager::FindEventZone
// (0x9383E0) returns it (the callers pass it through the identity cast 0x750040). No vptr, name
// ours; the meanings of the other columns wait for their users.
struct SEventZoneRecord
{
    // Values of nEntryRule (OnEventZoneObject).
    enum
    {
        RULE_CLOSED      = 0,   // never enterable
        RULE_OPEN        = 1,   // always enterable
        RULE_CONDITION_A = 2,   // closed while the stage conditions A (0x531750) hold
        RULE_CONDITION_AB = 3,  // closed while the stage conditions A or B (0x5317F0) hold
    };

    // 0x750050: the strings empty, no zone object.
    SEventZoneRecord();

    // 0x7501A0 (retn 8): the columns after the service column, then the zone object of the
    // region manager for the lowercase code name (slot 9, CreateZoneObject). Returns dwID.
    DWORD Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

    DWORD           dwID;               // +0x00 column 2
    LWString        strCodeName;        // +0x04 column 3 (the zone object's name, lowercase)
    LWString        strZoneType;        // +0x20 column 4 ("BARRICADE", "HEADQUARTERS", ...)
    DWORD           nEntryRule;         // +0x3C column 5, RULE_*
    DWORD           adwValue40[4];      // +0x40 columns 6..9
    LWString        astrText50[5];      // +0x50 columns 10..14 ([1] is the key of the name maps)
    SNavCallBack*   pZoneObject;        // +0xDC the region manager's zone object (CICATStruct puts
                                        //       its height into the structure's server position)
};

C_ASSERT(offsetof(SEventZoneRecord, strZoneType) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(SEventZoneRecord, nEntryRule) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(offsetof(SEventZoneRecord, astrText50) == (sizeof(void*) == 8 ? 96 : 0x50));
C_ASSERT(offsetof(SEventZoneRecord, pZoneObject) == (sizeof(void*) == 8 ? 256 : 0xDC));
C_ASSERT(sizeof(SEventZoneRecord) == (sizeof(void*) == 8 ? 264 : 0xE0));
