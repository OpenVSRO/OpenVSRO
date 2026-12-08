#pragma once

#include <windows.h>

// SSiegeBlessBuff: one row of refsiegeblessbuff.txt (data type 103 of CGlobalDataManager::LoadData
// 0x952890: a raw operator new(0x14), five number columns after the Service column). Filed by the
// second column in the per-key vectors of CGlobalDataManager's map at +0xB88. No vptr, names ours.
struct SSiegeBlessBuff
{
    DWORD   dwID;           // +00 column 2
    DWORD   dwKey;          // +04 column 3 (the map key)
    DWORD   dwValue08;      // +08 column 4
    DWORD   dwValue0C;      // +0C column 5
    DWORD   dwValue10;      // +10 column 6
};

C_ASSERT(sizeof(SSiegeBlessBuff) == 0x14);
