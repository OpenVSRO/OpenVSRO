#pragma once

// LevelGoldData.h: CLevelGoldData, one row of levelgold.txt. Obj LevelGoldData.cpp
// (0x97AB80..0x97AC20). Created and read by the data loader 0x952890 (GlobalDataManager.cpp, data
// type 32: new 0x10), which files it under the level Read returns (map at CGlobalDataManager
// +0x524, lookup with the data 0x938310 for CIFSpecialtyDeal).

#include <windows.h>

// LevelGoldRecord.h: SLevelGoldRecord, the data part of CLevelGoldData (LevelGoldData.h). No
// RTTI; name ours. levelgold.txt (data type 32) has no header line: 3 columns. Member names ours
// from the readers: the level key; dwGold is read by CIFSpecialtyDeal 0x74E230 / 0x74FCE0 (the
// trade goods price: 348 * value / (dwGold * 10 / 8)); the third column has no reader in the
// client (named after its column).


// SLevelGoldRecord (0x0C)
struct SLevelGoldRecord
{
    BYTE        byLevel;            // +00 column 1 (the key)
    DWORD       dwGold;             // +04 column 2
    DWORD       dwColumn3;          // +08 column 3 (no reader)
};

C_ASSERT(FIELD_OFFSET(SLevelGoldRecord, dwGold) == 0x04);
C_ASSERT(sizeof(SLevelGoldRecord) == 0x0C);

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CLevelGoldData (vftable 0xDE1124, 1 slot), size 0x10.
class CLevelGoldData
{
public:
    // 0x97AB80
    CLevelGoldData();
    // 0x97AB90 (scalar deleting dtor 0x97ABF0)
    virtual ~CLevelGoldData();                                                  // 0

    // 0x97ABE0
    SLevelGoldRecord* GetData();
    // 0x97ABA0: the 3 columns (pSeparators unused). Returns the level (mov al).
    BYTE Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SLevelGoldRecord m_Data;    // +04
};

C_ASSERT(FIELD_OFFSET(CLevelGoldData, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CLevelGoldData) == (sizeof(void*) == 8 ? 24 : 0x10));
