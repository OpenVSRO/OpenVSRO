#pragma once

// GhachaNpcData.h: CGhachaNpcData, one row of gachanpcmap.txt (the gacha machines of an NPC). Obj
// GhachaItemSetData.cpp (0x745500..0x7455C0, after CGhachaItemSetData). Created and read by the
// data loader 0x952890 (GlobalDataManager.cpp, data type 31: new 0x10), which files it under the
// NPC ID Read returns when it is not 0 (a row with Service 0 is not filed: the object leaks);
// after the file the loader walks the rows and looks up the trees of each row's selection gacha
// (GetSelectionGachaID). gachanpcmap.txt has no header line (4 columns); the client file is the
// server table _RefGachaNpcMap (Service, NPC_ID, SelectionGachaID, WasteGachaID: server
// RefGachaNpcMapData), so the member names follow it (the two gacha IDs are BYTEs here).

#include <windows.h>

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CGhachaNpcData (vftable 0xDB47A4, 1 slot), size 0x10.
class CGhachaNpcData
{
public:
    // 0x745500
    CGhachaNpcData();
    // 0x745520 (scalar deleting dtor 0x7455A0)
    virtual ~CGhachaNpcData();                                                  // 0

    // 0x745530: Service, then (when it is not 0) NPC_ID and the two gacha IDs (pSeparators
    // unused). Returns the NPC ID, 0 for a row with Service 0 (the other members stay as they
    // are).
    DWORD Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x745590 (the loader)
    BYTE GetSelectionGachaID();

public:
    BYTE        m_byService;            // +04 column 1
    DWORD       m_dwNpcID;              // +08 column 2 (the key)
    BYTE        m_bySelectionGachaID;   // +0C column 3
    BYTE        m_byWasteGachaID;       // +0D column 4 (no reader in the client)
};

C_ASSERT(FIELD_OFFSET(CGhachaNpcData, m_dwNpcID) == (sizeof(void*) == 8 ? 12 : 0x08));
C_ASSERT(FIELD_OFFSET(CGhachaNpcData, m_bySelectionGachaID) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(FIELD_OFFSET(CGhachaNpcData, m_byWasteGachaID) == (sizeof(void*) == 8 ? 17 : 0x0D));
C_ASSERT(sizeof(CGhachaNpcData) == (sizeof(void*) == 8 ? 24 : 0x10));
