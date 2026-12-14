#pragma once

// EventData.h: SEventData, one row of eventdata.txt. Constructor 0x8EC030 (no caller; the
// loader calls the identical copy 0x8F0620) and Read 0x8EC050, both in the TextStringManager.cpp
// range (a guess, README open question 4). No RTTI; name ours after the file. Created by the data
// loader 0x952890 (data type 69: new 0x20), which reads column 1 itself and files the row under
// it (0x92C7F0); dwID is never written (it stays 0). Column 2 is read and dropped; the file has
// no known header, so the kept string is named after its column. The destructor is implicit.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString

class CStringProcessW;
struct STRING_SEPARATORS_W;

// SEventData (0x20)
struct SEventData
{
    // 0x8EC030 (copy 0x8F0620): dwID 0, the string empty.
    SEventData();

    // 0x8EC050: column 2 into a local string (dropped), column 3 into strColumn3.
    void Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

    DWORD       dwID;                       // +00 0 (the loader keeps column 1 as the key)
    LWString    strColumn3;                 // +04 column 3
};

C_ASSERT(FIELD_OFFSET(SEventData, strColumn3) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(SEventData) == (sizeof(void*) == 8 ? 40 : 0x20));
