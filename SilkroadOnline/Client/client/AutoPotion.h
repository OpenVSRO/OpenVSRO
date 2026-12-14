#pragma once

// AutoPotion.h: CAutoPotion, the auto-potion settings of the local player and their firing
// ("D:\vss-od\Silkroad\Client\client\AutoPotion.cpp", 0x82CCA0..0x82D460). CGInterface creates it
// in its constructor (0x78D050: new 0x3C, kept at +0x6FC, accessor 0x741300; deleted by its
// destructor). Three entries (AUTO_POTION_HEALTH / MANA / CURE): each fires its shortcut slot of
// the under menu bar while the player's HP / MP is at or below the threshold (cure: while an
// abnormal state is on), repeated by the CGInterface timers 14 / 15 / 16 (CGInterface::OnTimer
// 0x789820 calls the Update* members; the HP / MP / state packet handler 0x8A9E30 starts them).
// The settings travel packed in three WORDs and a BYTE: the server sends them on login
// (ApplyPackedSettings, from CGInterface 0x786F30), SendSettings (0x7158) stores them.
// Dead in the original (not ported): 0x82CF00 CopySettings, 0x82D250 ResetSettings.

#include <windows.h>

#include "client/AutoPotionConfig.h"

enum
{
    AUTO_POTION_HEALTH  = 0,
    AUTO_POTION_MANA    = 1,
    AUTO_POTION_CURE    = 2,
    AUTO_POTION_COUNT   = 3,

    AUTO_POTION_MAX_SLOT            = 51,   // SetPotionSlotValue clamps the slot to it
    AUTO_POTION_DEFAULT_INTERVAL    = 500,  // ms, the timer period without a custom interval
};

// CAutoPotion (vftable 0xDD27BC), size 0x3C.
class CAutoPotion
{
public:
    // 0x82D010
    CAutoPotion();
    // 0x82CCC0 (the vftable store only)
    virtual ~CAutoPotion();

    // 0x82CD50 (CIFAutoPotion 0x741460 / 0x741590 / 0x741880)
    SAutoPotionConfig* GetPotionConfig(BYTE byType);
    // 0x82CCD0 (CIFAutoPotion 0x741590): switch the entry on / off; its timer flag is cleared.
    void SetPotionEnabled(BYTE byType, BYTE bEnabled);
    // 0x82CCF0 (CIFAutoPotion 0x741590): only AUTO_POTION_ACTION_USE_SHORTCUT is taken (slot clamped
    // to AUTO_POTION_MAX_SLOT); the timer flag is cleared for any mode.
    void SetPotionSlotValue(BYTE byType, BYTE byMode, DWORD dwSlot);
    // 0x82D060 (only the dead ResetSettings calls it): enabled, percent and action at once.
    void SetPotionConfig(BYTE byType, BYTE bEnabled, BYTE byPercent, BYTE byMode, DWORD dwSlot);
    // 0x82D0B0 (CIFAutoPotion 0x741590): the percent; the threshold follows.
    void SetPotionPercentage(BYTE byType, BYTE byPercent);
    // 0x82CDB0 (CICPlayer::SetMaxHealth / SetMaxMana, the setters above): dwThreshold = byPercent of
    // the local player's maximum HP (entry 0) / MP (entry 1); 1 for the cure entry.
    void UpdatePotionThreshold(BYTE byType);

    // 0x82CE70 / 0x82CE80 (packet handler 0x8A9E30)
    BYTE IsPotionEnabled(BYTE byType) { return m_aConfig[byType].bEnabled; }
    BYTE IsPotionTimerRunning(BYTE byType) { return m_aConfig[byType].bTimerRunning; }
    // 0x82CD30 / 0x82CD40 / 0x82CD90 / 0x82CDA0 (CIFAutoPotion)
    void  SetInterval(DWORD dwInterval) { m_dwInterval = dwInterval; }
    void  SetCustomIntervalEnabled(BYTE bEnabled) { m_bCustomInterval = bEnabled; }
    DWORD GetInterval() { return m_dwInterval; }
    BYTE  IsCustomIntervalEnabled() { return m_bCustomInterval; }

    // 0x82CE90: an entry with the shortcut action uses its under-menu-bar slot when it may.
    void UseConfiguredPotion(BYTE byType);
    // 0x82D0E0 / 0x82D160 / 0x82D1D0 (CGInterface::OnTimer 14 / 15 / 16, packet handler 0x8A9E30):
    // fire the entry while its condition holds and keep its timer running; else stop the timer.
    void UpdateHealthPotion();
    void UpdateManaPotion();
    void UpdateCurePotion();

    // 0x82CF60 (CGInterface 0x786F30): the packed settings of the three entries and the interval
    // (see SendSettings); every entry gets the shortcut action. Returns the custom-interval flag.
    BYTE ApplyPackedSettings(WORD wHealth, WORD wMana, WORD wCure, BYTE byInterval);
    // 0x82D2E0 (CIFAutoPotion 0x741590): packet 0x7158 with the packed settings.
    void SendSettings();

private:
    // The timer of one entry (the shared tail of UpdateHealthPotion / Mana / Cure).
    void StartPotionTimer(BYTE byType, DWORD dwTimerId);
    void StopPotionTimer(BYTE byType, DWORD dwTimerId);

public:
    SAutoPotionConfig   m_aConfig[AUTO_POTION_COUNT];  // +04
    BYTE                m_bCustomInterval;              // +34 the timers run at m_dwInterval
    BYTE                abyPad35[3];
    DWORD               m_dwInterval;                   // +38 ms (a multiple of 100 from the packet)
};

C_ASSERT(FIELD_OFFSET(CAutoPotion, m_aConfig) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(CAutoPotion, m_bCustomInterval) == (sizeof(void*) == 8 ? 56 : 0x34));
C_ASSERT(FIELD_OFFSET(CAutoPotion, m_dwInterval) == (sizeof(void*) == 8 ? 60 : 0x38));
C_ASSERT(sizeof(CAutoPotion) == (sizeof(void*) == 8 ? 64 : 0x3C));
