#pragma once

// MessageTipData.h: CMessageTipData, one row of messagetipdata.txt. Obj MessageTipData.cpp
// (0x97B430..0x97B600). Created and read by the loader 0x936BF0 (GlobalDataManager.cpp, data type
// 22, called from CPSOuterInterface 0x844CD0): the file is read with the NARROW CStringProcess (an
// ANSI text file; the shared BSLib one, SRO_CLIENT form) and a row is taken when its Service
// column is not 0; the row is filed under the ID Read returns (0x813D70).

#include <windows.h>

// MessageTipRecord.h: SMessageTipRecord, the data part of CMessageTipData (MessageTipData.h). No
// RTTI; name ours. messagetipdata.txt has no header line (7 columns: Service, then the 6 read
// here). Member names ours: the ID key, the text key (column 7, through SetRefDataString like the
// npcchat.txt msg_strid columns); columns 3..6 have no reader in the client yet (the record map is
// filled by 0x813D70 and read by the unported interface code): named after their columns.
// Implicit constructor / destructor inline in CMessageTipData's.


#include "BSLib/PoolStl.h"          // LWString

// SMessageTipRecord (0x28)
struct SMessageTipRecord
{
    DWORD       dwID;               // +00 column 2 (the key)
    BYTE        byColumn3;          // +04 column 3
    BYTE        byColumn4;          // +05 column 4
    BYTE        byColumn5;          // +06 column 5
    DWORD       dwColumn6;          // +08 column 6
    LWString    strTextStrID;       // +0C column 7 (text table key)
};

C_ASSERT(FIELD_OFFSET(SMessageTipRecord, dwColumn6) == 0x08);
C_ASSERT(FIELD_OFFSET(SMessageTipRecord, strTextStrID) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(sizeof(SMessageTipRecord) == (sizeof(void*) == 8 ? 48 : 0x28));

class CStringProcess;
struct STRING_SEPARATORS;

// CMessageTipData (vftable 0xDE1134, 1 slot), size 0x2C.
class CMessageTipData
{
public:
    // 0x97B5B0
    CMessageTipData();
    // 0x97B430 (scalar deleting dtor 0x97B5D0). eax: 0 (the xor that empties the string).
    virtual ~CMessageTipData();                                                 // 0

    // 0x97B5F0 (one ICF-folded "return this + 4" body; its caller 0x938000 is another record's)
    SMessageTipRecord* GetData();
    // 0x97B470: columns 2..7 (the text key converted to wide, MultiToLWString). Returns the ID.
    DWORD Read(CStringProcess* pLine, STRING_SEPARATORS* pSeparators);

public:
    SMessageTipRecord m_Data;   // +04
};

C_ASSERT(FIELD_OFFSET(CMessageTipData, m_Data) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CMessageTipData) == (sizeof(void*) == 8 ? 56 : 0x2C));
