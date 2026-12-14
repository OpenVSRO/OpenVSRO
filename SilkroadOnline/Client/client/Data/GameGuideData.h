#pragma once

// GameGuideData.h: CGameGuideData, one row of gameguidedata.txt (the game guide menu). Its code
// lies in the DropGoldData.cpp range of files.tsv (GetData 0x977030, record constructor 0x977AD0,
// destructor 0x977B50 .. scalar 0x977D20; Read 0x978020 at the GameGuideData.cpp anchor). Created
// and read by the data loader 0x952890 (GlobalDataManager.cpp, data type 6: new 0x48, rows with a
// Service column not 0), which files it under the ID Read returns.

#include <windows.h>

// GameGuideRecord.h: SGameGuideRecord, the data part of CGameGuideData (GameGuideData.h). No RTTI;
// name ours. gameguidedata.txt has no header line (7 columns: Service, then the 6 Read walks).
// Member names ours: the ID key; strTitleStrID is looked up in the text table (0x8C9BB0) by
// CIFGGMenu 0x766340 (through GetData 0x977030). Read discards the code-name column 3 and
// stores the content key from column 6 and the title key from column 7.
// Columns 4 / 5 have no reader in the client. Implicit constructor 0x977AD0 (out-of-line copy
// without caller), destructor inline in CGameGuideData's.


#include "BSLib/PoolStl.h"          // LWString

// SGameGuideRecord (0x44)
struct SGameGuideRecord
{
    DWORD       dwID;               // +00 column 2 (the key)
    BYTE        byColumn4;          // +04 column 4
    DWORD       dwColumn5;          // +08 column 5
    LWString    strColumn6;         // +0C column 6: content text key
    LWString    strTitleStrID;      // +28 column 7: title text key
};

C_ASSERT(FIELD_OFFSET(SGameGuideRecord, dwColumn5) == 0x08);
C_ASSERT(FIELD_OFFSET(SGameGuideRecord, strColumn6) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(FIELD_OFFSET(SGameGuideRecord, strTitleStrID) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(sizeof(SGameGuideRecord) == (sizeof(void*) == 8 ? 80 : 0x44));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CGameGuideData (vftable 0xDE10B0, 1 slot), size 0x48.
class CGameGuideData
{
public:
    // 0x977CF0
    CGameGuideData();
    // 0x977B50 (scalar deleting dtor 0x977D20)
    virtual ~CGameGuideData();                                                  // 0

    // 0x977030 (CIFGGMenu / CIFGGMainSlot / CIFGGSubSlot and 0x9376D0)
    SGameGuideRecord* GetData();
    // 0x978020: columns 2..7 after the Service column. Returns the ID.
    DWORD Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SGameGuideRecord m_Data;    // +04
};

C_ASSERT(FIELD_OFFSET(CGameGuideData, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CGameGuideData) == (sizeof(void*) == 8 ? 88 : 0x48));
