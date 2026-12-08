#pragma once

#include <windows.h>
#include "Client/CGame.h"                              // CGame::SILKCFG_OPTION_COUNT

// SSilkCfgRecord: SilkCfg's registry copy of the launcher settings (HKLM\<registry key>\Option,
// REG_BINARY, 0x13 bytes): CGame::m_dw530, the requested resolution and the option bytes. Written by
// CNIFOption::SaveOptions (0x5F7CE0) and the CIFOption twin (0x6EEC20). No RTTI; name ours.
#pragma pack(push, 1)
struct SSilkCfgRecord
{
    DWORD dw530;
    int   nRequestedWidth;
    int   nRequestedHeight;
    BYTE  abOption[CGame::SILKCFG_OPTION_COUNT];
};
#pragma pack(pop)
C_ASSERT(sizeof(SSilkCfgRecord) == 0x13);
