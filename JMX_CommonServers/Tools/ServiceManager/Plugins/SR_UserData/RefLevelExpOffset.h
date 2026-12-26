#pragma once

#include <windows.h>

class CRefDataParser;

// A LevelData row (RTTI RefLevelExpOffset, vftable 0x100A7904, 1 slot: Parse; 0x28 bytes). The
// Exp_M, Cost_M, Cost_ST and GUST_Mob_Exp columns are read and dropped. The __int64 aligns the
// class to 8: the fields start at +8, after the vftable pointer and its padding.
class RefLevelExpOffset
{
public:
    // 0x10027DD0
    virtual bool Parse(CRefDataParser& parser);

    DWORD GetRefDataKey() const { return m_byLvl; }

public:
    BYTE    m_byLvl;            // +8
    __int64 m_nExp_C;           // +10  atol of the column, sign-extended
    DWORD   m_dwJobExp_Trader;  // +18
    DWORD   m_dwJobExp_Robber;  // +1C
    DWORD   m_dwJobExp_Hunter;  // +20
};
