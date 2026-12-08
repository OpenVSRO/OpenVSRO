#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "SDisplayConfig.h"

// SDisplaySettings: the display settings of CGame (embedded at CGame+0x570; 0x835240 returns its
// address): two display configurations and the index of the selected one. No RTTI; name ours. 0x5C
// bytes (CGame's texture loader follows at +0x5CC).
struct SDisplaySettings
{
    enum { CONFIG_COUNT = 2 };

    // 0x5F7620 (index InitDisplayModes): every configuration 1024 x 768, middle preset (saved as the
    // custom set too), byOption21 2; configuration 0 selected.
    SDisplaySettings();

    SDisplayConfig&       GetSelectedConfig()       { return aConfig[nSelected]; }
    const SDisplayConfig& GetSelectedConfig() const { return aConfig[nSelected]; }

    BYTE           nSelected;                 // +0x00 index into aConfig
    BYTE           abReserved01[3];           // +0x01
    SDisplayConfig aConfig[CONFIG_COUNT];     // +0x04
};
C_ASSERT(sizeof(SDisplaySettings) == 0x5C);
C_ASSERT(offsetof(SDisplaySettings, aConfig) == 0x04);
