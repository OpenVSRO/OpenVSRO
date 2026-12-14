#pragma once

// MasteryData.h: CMasteryData, one row of SkillMasteryData.txt. Obj MasteryData.cpp (0x95F230..;
// GetData sits just before the files.tsv start 0x95F240). Created and read by the data loader
// 0x952890 (GlobalDataManager.cpp).

#include <windows.h>

// MasteryRecord.h: SMasteryRecord, the data part of CMasteryData (MasteryData.h). No RTTI;
// name ours, member names from the header line of SkillMasteryData.txt. Its destructor is the
// out-of-line 0x8BFB70 (one body with a same-layout struct of CSOPackageItem: ICF fold); no
// constructor body (inline in CMasteryData's).


#include "BSLib/PoolStl.h"          // LWString, LString

// SMasteryRecord (0x9C)
struct SMasteryRecord
{
    int         nID;                    // +00 Mastery ID
    LWString    strNameCode;            // +04 MasteryNameCode ("Mastery Name - Do Not Use" before it is skipped)
    int         nGroupNum;              // +20 GroupNum
    LWString    strDescriptionID;       // +24 Mastery Description ID
    LWString    strTabNameCode;         // +40 Tab Name Code
    int         nTabID;                 // +5C Type (TabID)
    BYTE        bySkillToolTipType;     // +60 SkillToolTipType
    BYTE        byWeaponType[3];        // +61 Weapon Type 1..3
    LString     strIcon;                // +64 Mastery Icon (converted to ANSI)
    LString     strFocusIcon;           // +80 Mastery Focus Icon
};

C_ASSERT(FIELD_OFFSET(SMasteryRecord, strIcon) == (sizeof(void*) == 8 ? 120 : 0x64));
C_ASSERT(sizeof(SMasteryRecord) == (sizeof(void*) == 8 ? 184 : 0x9C));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CMasteryData (vftable 0xDDFA80, 1 slot), size 0xA0.
class CMasteryData
{
public:
    // 0x95F250
    CMasteryData();
    // 0x95F240 (scalar deleting dtor 0x95F2B0)
    virtual ~CMasteryData();                                                  // 0

    // 0x95F230
    SMasteryRecord* GetData();
    // 0x95F2D0: the columns after the ones the loader reads first (pLine: the row, pSeparators: the
    // loader's tab set). Returns the ID column.
    int Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SMasteryRecord m_Data;     // +04
};

C_ASSERT(sizeof(CMasteryData) == (sizeof(void*) == 8 ? 192 : 0xA0));
