#pragma once

// LevelData.h: CLevelData, one row of leveldata.txt (the experience table). Obj LevelData.cpp
// (0x97AA90..0x97AB80). Created and read by the data loader 0x952890 (GlobalDataManager.cpp, data
// type 8: new 0x38), which files it under the level Read returns; GetData is read by
// CIFSkillPracticeBox 0x7063D0 and 0x937F20.

#include <windows.h>

// LevelRecord.h: SLevelRecord, the data part of CLevelData (LevelData.h). No RTTI; name ours,
// member names after the server's _RefLevel columns (leveldata.txt has no header line: 9 columns,
// the server's order). The client keeps GUST_Mob_Exp (column 6) behind the three JobExp columns
// (the server record has it before them). No constructor / destructor body.


// SLevelRecord (0x30, 8-aligned by the __int64)
struct SLevelRecord
{
    BYTE        byLvl;              // +00 Lvl
    __int64     nExp_C;             // +08 Exp_C (experience to the next level)
    int         nExp_M;             // +10 Exp_M
    int         nCost_M;            // +14 Cost_M
    int         nCost_ST;           // +18 Cost_ST
    int         nJobExp_Trader;     // +1C JobExp_Trader
    int         nJobExp_Robber;     // +20 JobExp_Robber
    int         nJobExp_Hunter;     // +24 JobExp_Hunter
    int         nGUST_Mob_Exp;      // +28 GUST_Mob_Exp
};

C_ASSERT(FIELD_OFFSET(SLevelRecord, nExp_C) == 0x08);
C_ASSERT(FIELD_OFFSET(SLevelRecord, nGUST_Mob_Exp) == 0x28);
C_ASSERT(sizeof(SLevelRecord) == 0x30);

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CLevelData (vftable 0xDE111C, 1 slot), size 0x38 (the record at +08: __int64 alignment).
class CLevelData
{
public:
    // 0x97AA90
    CLevelData();
    // 0x97AAA0 (scalar deleting dtor 0x97AB60)
    virtual ~CLevelData();                                                      // 0

    // 0x97AB50
    SLevelRecord* GetData();
    // 0x97AAB0: the 9 columns after the Service column (pSeparators unused: numbers only).
    // Returns the level.
    BYTE Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SLevelRecord m_Data;        // +08
};

C_ASSERT(FIELD_OFFSET(CLevelData, m_Data) == 0x08);
C_ASSERT(sizeof(CLevelData) == 0x38);
