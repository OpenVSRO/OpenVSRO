#pragma once

// SkillGroupData.h: CSkillGroupData, one row of skillgroup.txt (the skill groups of a mastery).
// Obj SkillData.cpp (0x960920..0x96F0C0; one class per file here). Created and read by the data
// loader 0x952890 (data type 23), which files it under the mastery (Read's high word).

#include <windows.h>

// SkillGroupRecord.h: SSkillGroupRecord, the data part of CSkillGroupData (SkillGroupData.h). No
// RTTI; name ours, member names from the skillgroup.txt header ("//Service <group name> MasteryID
// MasteryTempName <group> Row Description ID ICON"; the bracketed columns are Korean). No
// implicit constructor body; destructor 0x96EE50 (out of line).


#include "BSLib/PoolStl.h"          // LWString, LString

// SSkillGroupRecord (0x3C)
struct SSkillGroupRecord
{
    WORD        wMasteryID;         // +00 257
    WORD        wRow;               // +02 the group's row (0, 1 ...)
    LWString    strDescStrID;       // +04 UIIT_STT_MASTERY_GROUP_VI_0 (text table key)
    LString     strIcon;            // +20 "icon\" + skillgroup\china\pack_sword_smash.ddj
};

C_ASSERT(FIELD_OFFSET(SSkillGroupRecord, strIcon) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(sizeof(SSkillGroupRecord) == (sizeof(void*) == 8 ? 72 : 0x3C));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CSkillGroupData (vftable 0xDE0F9C, 1 slot), size 0x40.
class CSkillGroupData
{
public:
    // 0x96F060
    CSkillGroupData();
    // 0x96EEB0 (scalar deleting dtor 0x96F090, no IDA function there)
    virtual ~CSkillGroupData();                                                // 0

    // 0x96EEC0: the columns after the Service column (the group name and MasteryTempName
    // columns are skipped). Returns MAKELONG(wRow, wMasteryID).
    DWORD Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x96EE20 (inline)
    SSkillGroupRecord* GetData() { return &m_Data; }

public:
    SSkillGroupRecord m_Data;   // +04
};

C_ASSERT(sizeof(CSkillGroupData) == (sizeof(void*) == 8 ? 80 : 0x40));
