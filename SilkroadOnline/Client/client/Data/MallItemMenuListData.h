#pragma once

// MallItemMenuListData.h: CMallItemMenuListData, one menu row of mallitemmenulistdata.txt. Obj
// MallItemMenuListData.cpp (0x97FBD0..0x97FDF0). Created and read by the data loader 0x952890
// (GlobalDataManager.cpp, section "ITEMMALL_MENU_LIST": new 0x7C), which files it under the WORD
// Read returns.

#include <windows.h>

// MallItemMenuListRecord.h: SMallItemMenuListRecord, the data part of CMallItemMenuListData
// (MallItemMenuListData.h). No RTTI; name ours. mallitemmenulistdata.txt has no header line; the
// loader reads column 1 (_wtol: 0 skips the row) and only the "ITEMMALL_MENU_LIST" section makes
// these records (the "ITEMMALL_HOTITEM_LIST" rows are another 0x20-byte object). Member names
// ours: the ID key; the two wide columns go through SetRefDataString (text table keys, like the
// other records' strid columns), the two narrow ones are converted with WideToMulti (file paths,
// like CActionWndData's icon). The item mall windows that read them are unported: the members are
// named after their columns. Implicit constructor inline in CMallItemMenuListData's; the
// destructor 0x97FB20 is out-of-line (called by CMallItemMenuListData's).


#include "BSLib/PoolStl.h"          // LString, LWString

// SMallItemMenuListRecord (0x78)
struct SMallItemMenuListRecord
{
    DWORD       dwID;               // +00 column 2 (the key; Read returns its low WORD)
    LWString    strColumn3StrID;    // +04 column 3 (text table key)
    LWString    strColumn4StrID;    // +20 column 4 (text table key)
    LString     strColumn5Path;     // +3C column 5
    LString     strColumn6Path;     // +58 column 6
    BYTE        byColumn7;          // +74 column 7
    BYTE        byColumn8;          // +75 column 8
    BYTE        byColumn9;          // +76 column 9
    BYTE        byColumn10;         // +77 column 10
};

C_ASSERT(FIELD_OFFSET(SMallItemMenuListRecord, strColumn4StrID) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(FIELD_OFFSET(SMallItemMenuListRecord, strColumn5Path) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(FIELD_OFFSET(SMallItemMenuListRecord, byColumn7) == (sizeof(void*) == 8 ? 136 : 0x74));
C_ASSERT(sizeof(SMallItemMenuListRecord) == (sizeof(void*) == 8 ? 144 : 0x78));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CMallItemMenuListData (vftable 0xDE11B8, 1 slot), size 0x7C.
class CMallItemMenuListData
{
public:
    // 0x97FD80
    CMallItemMenuListData();
    // 0x97FBD0 (scalar deleting dtor 0x97FDC0)
    virtual ~CMallItemMenuListData();                                           // 0

    // 0x97FDE0 (no caller)
    SMallItemMenuListRecord* GetData();
    // 0x97FBE0: columns 2..10. Returns the low WORD of the ID.
    WORD Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SMallItemMenuListRecord m_Data;     // +04
};

C_ASSERT(FIELD_OFFSET(CMallItemMenuListData, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CMallItemMenuListData) == (sizeof(void*) == 8 ? 152 : 0x7C));
