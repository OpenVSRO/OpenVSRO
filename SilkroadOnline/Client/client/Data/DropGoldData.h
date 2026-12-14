#pragma once

// DropGoldData.h: CDropGoldData, one row of dg.txt. Obj DropGoldData.cpp (0x976FA0..0x977030).
// Created and read by the data loader 0x952890 (GlobalDataManager.cpp, data type 28: new 0x10),
// which files it under the level Read returns (map at CGlobalDataManager +0x47C, lookup 0x937610;
// the data through 0x937670 for CIFSkillRemovalBox).

#include <windows.h>

// DropGoldRecord.h: SDropGoldRecord, the data part of CDropGoldData (DropGoldData.h). No RTTI;
// name ours. dg.txt (textdata\dg.txt, data type 28) has no header line: 3 columns. Member names
// ours: the level key, then the two gold columns named after the server's _RefDropGold
// (GoldMin / GoldMax; the client file has no Prob column). CIFSkillRemovalBox 0x706FB0 reads
// dwGoldMin of the player's level as the base of the skill / mastery removal cost
// (dwGoldMin / 0.8 * 80 * (level / 10 + 1) per level); dwGoldMax has no reader in the client.


// SDropGoldRecord (0x0C)
struct SDropGoldRecord
{
    BYTE        byLevel;            // +00 column 1 (the key)
    DWORD       dwGoldMin;          // +04 column 2
    DWORD       dwGoldMax;          // +08 column 3
};

C_ASSERT(FIELD_OFFSET(SDropGoldRecord, dwGoldMin) == 0x04);
C_ASSERT(sizeof(SDropGoldRecord) == 0x0C);

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CDropGoldData (vftable 0xDE10A8, 1 slot), size 0x10.
class CDropGoldData
{
public:
    // 0x976FA0
    CDropGoldData();
    // 0x976FB0 (scalar deleting dtor 0x977010)
    virtual ~CDropGoldData();                                                   // 0

    // 0x977000 (one ICF-folded "return this + 4" body)
    SDropGoldRecord* GetData();
    // 0x976FC0: the 3 columns (pSeparators unused: numbers only). Returns the level, zero-extended
    // (movzx eax; the loader keeps the low byte).
    int Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SDropGoldRecord m_Data;     // +04
};

C_ASSERT(FIELD_OFFSET(CDropGoldData, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CDropGoldData) == (sizeof(void*) == 8 ? 24 : 0x10));
