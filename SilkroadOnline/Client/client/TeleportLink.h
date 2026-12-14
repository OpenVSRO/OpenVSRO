#pragma once

// TeleportLink.h: CTeleportLink, one row of teleportlink.txt ("1 1 2 5000 1 0 0 ..."). Obj
// TeleportData.cpp (0x976C60..0x976D70; one class per file here). Created and read by the data
// loader 0x952890 (data type 19), which then adds the link to its owner CTeleportData.

#include <windows.h>

#include "client/TeleportLinkRecord.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CTeleportLink (vftable 0xDE1098, 1 slot), size 0x58.
class CTeleportLink
{
public:
    // 0x976C60: stores the vptr only (m_dwUserData and m_Data stay uninitialised).
    CTeleportLink();
    // 0x976C70 (scalar deleting dtor 0x976D50)
    virtual ~CTeleportLink();                                                  // 0

    // 0x976C80: the columns after the Service column (pSeparators unused). Returns the owner
    // teleport ID.
    int Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x976D20
    STeleportLinkRecord* GetData();
    // 0x976D30 (no caller). Returns dwValue.
    DWORD SetUserData(DWORD dwValue);
    // 0x976D40 (no caller)
    DWORD GetUserData();

public:
    DWORD               m_dwUserData;   // +04 only the two accessors use it (no caller): meaning unknown
    STeleportLinkRecord m_Data;         // +08
};

C_ASSERT(sizeof(CTeleportLink) == (sizeof(void*) == 8 ? 96 : 0x58));
