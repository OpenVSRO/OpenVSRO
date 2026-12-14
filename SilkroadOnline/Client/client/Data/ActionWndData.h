#pragma once

// ActionWndData.h: CActionWndData, one row of actionwnddata.txt (the actions of the action
// window). Obj ActionWndData.cpp (GetData 0x976D70 and the record's constructor / destructor
// 0x976D80 / 0x976DA0 lie before the files.tsv start 0x976E00). Created and read by the data loader
// 0x952890 (GlobalDataManager.cpp, data type 9: new 0x4C), which files it under the ID Read
// returns; CIFAction 0x6A4870 builds its slots from the rows (lookup 0x938090).

#include <windows.h>

// ActionWndRecord.h: SActionWndRecord, the data part of CActionWndData (ActionWndData.h). No RTTI;
// name ours. actionwnddata.txt has only two commented data lines (7 columns: ID, 1, name, UIIT
// text key, icon path, 1, 5), no column names. Member names ours from CIFAction 0x6A4870 (through
// GetData 0x976D70): dwEnable (not 0: the action gets a slot), strUIITStrID (looked up in the
// text table, 0x8C9BB0, for the slot; except ID 1015), strIconPath (the slot icon), dwSlotTab (the
// slot group 1..4, else assert "Slot Overflow", IFAction.cpp line 198) and dwSlotIndex (the slot
// in that group). Read retains the column-4 key for the tooltip lookup.
// Implicit constructor 0x976D80 / destructor 0x976DA0 (out-of-line; the destructor is called by
// CActionWndData's, the constructor copy has no caller).


#include "BSLib/PoolStl.h"          // LString, LWString

// SActionWndRecord (0x48)
struct SActionWndRecord
{
    DWORD       dwID;               // +00 column 1 (the key)
    DWORD       dwEnable;           // +04 column 2
    LWString    strUIITStrID;       // +08 column 4: tooltip text-table key
    LString     strIconPath;        // +24 column 5
    DWORD       dwSlotTab;          // +40 column 6
    DWORD       dwSlotIndex;        // +44 column 7
};

C_ASSERT(FIELD_OFFSET(SActionWndRecord, strUIITStrID) == 0x08);
C_ASSERT(FIELD_OFFSET(SActionWndRecord, strIconPath) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(FIELD_OFFSET(SActionWndRecord, dwSlotTab) == (sizeof(void*) == 8 ? 72 : 0x40));
C_ASSERT(sizeof(SActionWndRecord) == (sizeof(void*) == 8 ? 80 : 0x48));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CActionWndData (vftable 0xDE10A0, 1 slot), size 0x4C.
class CActionWndData
{
public:
    // 0x976E10
    CActionWndData();
    // 0x976E00 (scalar deleting dtor 0x976E40)
    virtual ~CActionWndData();                                                  // 0

    // 0x976D70
    SActionWndRecord* GetData();
    // 0x976E60: the 7 columns. Returns the ID.
    DWORD Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SActionWndRecord m_Data;    // +04
};

C_ASSERT(FIELD_OFFSET(CActionWndData, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CActionWndData) == (sizeof(void*) == 8 ? 88 : 0x4C));
