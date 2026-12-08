#pragma once

// AutoPotionConfig.h: SAutoPotionConfig, one entry (HP / MP / cure) of CAutoPotion
// (AutoPotion.h). No RTTI; struct and member names ours (AutoPotion.cpp).

#include <windows.h>

#include "AutoPotionAction.h"

// SAutoPotionConfig (0x10)
struct SAutoPotionConfig
{
    // 0x82CCA0
    SAutoPotionConfig() : bEnabled(0), bTimerRunning(0), byPercent(0), dwThreshold(0) {}

    BYTE                bEnabled;       // +00 the entry is switched on
    BYTE                bTimerRunning;  // +01 its CGInterface timer (14 / 15 / 16) is started
    BYTE                byPercent;      // +02 fire at or below this percent of the maximum (0..127)
    BYTE                byPad03;
    DWORD               dwThreshold;    // +04 byPercent of the maximum HP / MP (UpdatePotionThreshold)
    SAutoPotionAction   action;         // +08
};

C_ASSERT(FIELD_OFFSET(SAutoPotionConfig, dwThreshold) == 0x04);
C_ASSERT(FIELD_OFFSET(SAutoPotionConfig, action) == 0x08);
C_ASSERT(sizeof(SAutoPotionConfig) == 0x10);
