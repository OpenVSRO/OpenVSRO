#pragma once

#include <windows.h>

class CRefDataParser;

// A RefServerEventID row: only its first column, the ID (RTTI RefServerEventID, vftable
// 0x100A7914, 1 slot: Parse; 8 bytes).
class RefServerEventID
{
public:
    // 0x10028040
    virtual bool Parse(CRefDataParser& parser);

    DWORD GetRefDataKey() const { return m_dwID; }

public:
    DWORD   m_dwID;     // +4
};
