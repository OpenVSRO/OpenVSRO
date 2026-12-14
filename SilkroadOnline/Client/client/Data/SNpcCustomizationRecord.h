#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LWString

// SNpcCustomizationRecord: one row of the NPC customization table (data type 72 of the global data
// loader 0x952890: operator new(0x60), ctor 0x9D4690, Parse 0x9D4510, string teardown 0x9D4600 via
// the thunk 0x9D4680; no vptr, no RTTI, name ours). CGlobalDataManager files it under its code name
// (map at +0x648, finder 0x93F460) and CICNPC::ReadSpawnData overrides the NPC's model, name, size,
// scale and heading with it. The constructor 0x9D4690 and the string teardown 0x9D4600 are the
// implicit member-wise ones of the three LWString members.
class CStringProcessW;
struct STRING_SEPARATORS_W;

struct SNpcCustomizationRecord
{
    LWString strCodeName;      // +0x00 the NPC's CodeName128 (the key; Parse skips the 3 next columns)
    LWString strModelFile;     // +0x1C model file (wide; replaces the character record's strModelFile)
    LWString strNameStrID;     // +0x38 name text key (replaces the record's strNameStrID)
    int      nScalePercent;    // +0x54 model scale in percent (100 = unscaled; 0 also clears the name)
    float    fSize;            // +0x58 nonzero: half of it becomes the model record's height
    float    fHeadingOffset;   // +0x5C radians (Parse converts the degree column), added to the heading

    // 0x9D4510: one event_npc_look.txt row.
    void Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
};

C_ASSERT(sizeof(LWString) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SNpcCustomizationRecord, strModelFile)   == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SNpcCustomizationRecord, strNameStrID)   == (sizeof(void*) == 8 ? 64 : 0x38));
C_ASSERT(offsetof(SNpcCustomizationRecord, nScalePercent)  == (sizeof(void*) == 8 ? 96 : 0x54));
C_ASSERT(offsetof(SNpcCustomizationRecord, fSize)          == (sizeof(void*) == 8 ? 100 : 0x58));
C_ASSERT(offsetof(SNpcCustomizationRecord, fHeadingOffset) == (sizeof(void*) == 8 ? 104 : 0x5C));
C_ASSERT(sizeof(SNpcCustomizationRecord) == (sizeof(void*) == 8 ? 112 : 0x60));
