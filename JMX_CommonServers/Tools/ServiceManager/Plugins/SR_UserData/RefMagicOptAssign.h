#pragma once

#include <windows.h>
#include <string>

class CRefDataParser;

// A MagicOptionAssign row (RTTI RefMagicOptAssign, vftable 0x100A78FC, 1 slot: Parse; 0x2C4
// bytes; constructed in its loader 0x100295C0). The Service column is read and dropped.
class RefMagicOptAssign
{
public:
    // 0x10027D10
    virtual bool Parse(CRefDataParser& parser);

    // Key of the manager's map: Race | TID3 << 16 | TID4 << 24.
    DWORD GetRefDataKey() const
    {
        return m_byRace | ((DWORD)MAKEWORD(m_byTID3, m_byTID4) << 16);
    }

public:
    BYTE        m_byRace;               // +4
    BYTE        m_byTID3;               // +5
    BYTE        m_byTID4;               // +6
    std::string m_astrAvailMOpt[25];    // +8   MOptName128 of the options ("xxx" when unused)
};
