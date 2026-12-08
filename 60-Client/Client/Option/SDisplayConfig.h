#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "SDisplayQuality.h"

// SDisplayConfig: one display configuration of CGame's display settings (SDisplaySettings::aConfig[];
// GetCurrentDisplayConfig 0x4F9CD0 returns the selected one). No RTTI; name ours. 0x2C bytes (the
// configurations are 44 bytes apart): the active quality set, a saved custom set, the preset that
// produced the active set and the screen resolution.
struct SDisplayConfig
{
    enum
    {
        PRESET_LOW    = 0,
        PRESET_MIDDLE = 1,
        PRESET_HIGH   = 2,
        PRESET_3      = 3,   // a reduced set (role not recovered)
        PRESET_CUSTOM = 4    // the saved custom set becomes the active one
    };

    // 0x5015A0 (index ApplyLayoutPreset): remember byPreset and load its quality set into `current`.
    void ApplyPreset(BYTE byNewPreset);

    SDisplayQuality current;          // +0x00 the active quality set
    SDisplayQuality custom;           // +0x10 the saved custom set (PRESET_CUSTOM)
    BYTE            byPreset;         // +0x20 the preset that produced `current`
    BYTE            byOption21;       // +0x21 2 by default (SDisplaySettings)
    WORD            wReserved22;      // +0x22
    int             nScreenWidth;     // +0x24 screen resolution (CPSOuterInterface::ShowQuitDialog centres on it)
    int             nScreenHeight;    // +0x28
};
C_ASSERT(sizeof(SDisplayConfig) == 0x2C);
C_ASSERT(offsetof(SDisplayConfig, custom)        == 0x10);
C_ASSERT(offsetof(SDisplayConfig, byPreset)      == 0x20);
C_ASSERT(offsetof(SDisplayConfig, byOption21)    == 0x21);
C_ASSERT(offsetof(SDisplayConfig, nScreenWidth)  == 0x24);
C_ASSERT(offsetof(SDisplayConfig, nScreenHeight) == 0x28);
