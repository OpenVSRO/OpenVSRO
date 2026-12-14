#pragma once

// CWorldMapGuideDataManager.h: despite the "Manager" name this is a single 0x40-byte RECORD, one per
// row of worldmapguidedata.txt. CGlobalDataManager's loader (0x952890, data type 89, case 1) does
// operator new(0x40) at 0x9578B5, constructs at 0x9578D1, fills the record through a foreign reader
// (0x96FBF0, ParseRecord), then stores it in a map on the global manager (+0x780). The class owns
// NO container and has NO base class. This file holds only the lifetime methods (ctor 0x96FBB0,
// dtor 0x96FB10, scalar deleting dtor 0x96FBD0); all three are compiler-generated and trivial.
// One class per file.

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, int

#include "BSLib/PoolStl.h"          // LWString

// CWorldMapGuideDataManager (vftable 0xDE0FB4, slot 0 = scalar deleting dtor 0x96FBD0), size 0x40.
// No base class.
class CStringProcessW;
struct STRING_SEPARATORS_W;

class CWorldMapGuideDataManager
{
public:
    // 0x96FBB0
    CWorldMapGuideDataManager();
    // 0x96FB10 (scalar deleting dtor 0x96FBD0, vtable slot 0)
    virtual ~CWorldMapGuideDataManager();                               // slot 0

    // 0x96FBF0 (`retn 0Ch`): read one MAP_MANAGER row of worldmapguidedata.txt from pLine: the guide text
    // (first token), then eight integers (the 'x' between the groups is skipped); the guide text is also
    // copied into *pOutKey, which is returned.
    LWString* ParseRecord(LWString* pOutKey, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    // +04..+20: eight DWORD values ParseRecord (0x96FBF0) reads in sequence (integer pairs with a 'x'
    // (120) skipped between groups). The ctor does NOT initialise them -- the record is uninitialised
    // until the reader fills it (original quirk; preserved). Field names are provisional: the reader only
    // shows the order, not the meaning.
    int field04;        // +04
    int field08;        // +08
    int field0C;        // +0C
    int field10;        // +10
    int field14;        // +14
    int field18;        // +18
    int field1C;        // +1C
    int field20;        // +20
    // +24: the guide text. Default-constructed empty by the ctor; set by ParseRecord (the first token). The dtor's
    // only real work is this member's teardown (POOLSTL_ALLOCATOR wide-string free of 2*res+2 bytes).
    LWString guideName; // +24 (0x1C), ends at 0x40
};

C_ASSERT(FIELD_OFFSET(CWorldMapGuideDataManager, field04) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideDataManager, field20) == (sizeof(void*) == 8 ? 36 : 0x20));
C_ASSERT(FIELD_OFFSET(CWorldMapGuideDataManager, guideName) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(sizeof(LWString) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(sizeof(CWorldMapGuideDataManager) == (sizeof(void*) == 8 ? 72 : 0x40));
