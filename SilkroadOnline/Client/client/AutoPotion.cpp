#include "client/AutoPotion.h"

#include "BSLib/BSDebug.h"                  // BS_ASSERT_DIALOG
#include "client/CICPlayer.h"               // g_pLocalPlayer
#include "client/CGInterface.h"             // g_pCGInterface (the potion timers)
#include "client/CNInterfaceResource.h"     // g_NInterfaceResource
#include "client/CNIFUnderMenuBar.h"        // the shortcut slots
#include "client/MsgStreamBuffer.h"         // CMsgStreamBuffer
#include "client/CGame.h"                   // BeginNetRequest / SendNetMessage

namespace
{
    const DWORD NIF_UNDER_MENU_BAR          = 175;      // CNInterfaceResource::GetInterface
    const WORD  OPCODE_AUTO_POTION_SETTINGS = 0x7158;
    const BYTE  AUTO_POTION_SETTINGS_KIND   = 2;        // the first byte of 0x7158

    // CGInterface timers of the three entries (CGInterface::OnTimer 0x789820).
    const DWORD TIMER_AUTO_POTION_HEALTH    = 14;
    const DWORD TIMER_AUTO_POTION_MANA      = 15;
    const DWORD TIMER_AUTO_POTION_CURE      = 16;

    const WORD  STATE_BIT_ALIVE             = 0x0001;   // CICharactor::m_wActiveStates, state 0
    // CICharactor::m_dwAbnormalMask bits (names ours, vSRO abnormal-state order).
    const DWORD ABNORMAL_ZOMBIE             = 0x00000020;   // no HP potion
    const DWORD ABNORMAL_STUN               = 0x00004000;   // no cure potion

    // The packed form of one entry (ApplyPackedSettings / SendSettings).
    const WORD  PACKED_ENABLED              = 0x8000;
    const WORD  PACKED_PERCENT_MASK         = 0x7F00;
    const BYTE  PACKED_CUSTOM_INTERVAL      = 0x80;
    const BYTE  PACKED_INTERVAL_MASK        = 0x7F;
    const int   PACKED_MAX_SLOT             = 40;   // the original clamp, no longer used (Not in the original (fix): )
}

// 0x82D010. m_bCustomInterval is not set by the original (operator new memory).
CAutoPotion::CAutoPotion()
    : m_dwInterval(AUTO_POTION_DEFAULT_INTERVAL)
{
}

// 0x82CCC0
CAutoPotion::~CAutoPotion()
{
}

// 0x82CD50
SAutoPotionConfig* CAutoPotion::GetPotionConfig(BYTE byType)
{
    BS_ASSERT_DIALOG(byType < AUTO_POTION_COUNT);
    return &m_aConfig[byType];
}

// 0x82CCD0
void CAutoPotion::SetPotionEnabled(BYTE byType, BYTE bEnabled)
{
    if (byType >= AUTO_POTION_COUNT)
        return;
    m_aConfig[byType].bEnabled = bEnabled;
    m_aConfig[byType].bTimerRunning = 0;
}

// 0x82CCF0
void CAutoPotion::SetPotionSlotValue(BYTE byType, BYTE byMode, DWORD dwSlot)
{
    if (byType >= AUTO_POTION_COUNT)
        return;
    if (byMode == AUTO_POTION_ACTION_USE_SHORTCUT)
    {
        m_aConfig[byType].action.byMode = AUTO_POTION_ACTION_USE_SHORTCUT;
        m_aConfig[byType].action.dwSlot = (dwSlot >= AUTO_POTION_MAX_SLOT) ? AUTO_POTION_MAX_SLOT : dwSlot;
    }
    m_aConfig[byType].bTimerRunning = 0;
}

// 0x82D060
void CAutoPotion::SetPotionConfig(BYTE byType, BYTE bEnabled, BYTE byPercent, BYTE byMode, DWORD dwSlot)
{
    if (byType >= AUTO_POTION_COUNT)
        return;
    m_aConfig[byType].bEnabled = bEnabled;
    m_aConfig[byType].byPercent = byPercent;
    SetPotionSlotValue(byType, byMode, dwSlot);
    m_aConfig[byType].bTimerRunning = 0;
    UpdatePotionThreshold(byType);
}

// 0x82D0B0
void CAutoPotion::SetPotionPercentage(BYTE byType, BYTE byPercent)
{
    if (byType >= AUTO_POTION_COUNT)
        return;
    m_aConfig[byType].byPercent = byPercent;
    m_aConfig[byType].bTimerRunning = 0;
    UpdatePotionThreshold(byType);
}

// 0x82CDB0. The rate is a float (percent / 100.0), the product is truncated through __int64.
void CAutoPotion::UpdatePotionThreshold(BYTE byType)
{
    BS_ASSERT_DIALOG(byType < AUTO_POTION_COUNT);
    if (!g_pLocalPlayer)
        return;
    DWORD dwMax = 1;
    if (byType == AUTO_POTION_HEALTH)
        dwMax = g_pLocalPlayer->m_dwMaxHealth;
    else if (byType == AUTO_POTION_MANA)
        dwMax = g_pLocalPlayer->m_dwMaxMana;
    float fRate = (float)(m_aConfig[byType].byPercent / 100.0);
    m_aConfig[byType].dwThreshold = (DWORD)(__int64)(fRate * (double)dwMax);
}

// 0x82CE90
void CAutoPotion::UseConfiguredPotion(BYTE byType)
{
    BS_ASSERT_DIALOG(byType < AUTO_POTION_COUNT);
    SAutoPotionAction& action = m_aConfig[byType].action;
    if (action.byMode != AUTO_POTION_ACTION_USE_SHORTCUT)
        return;
    CNIFUnderMenuBar* pBar = static_cast<CNIFUnderMenuBar*>(g_NInterfaceResource.GetInterface(NIF_UNDER_MENU_BAR));
    if (pBar->CanUseItemShortcut(action.dwSlot))
        pBar->UseShortcutSlot(action.dwSlot);
}

void CAutoPotion::StartPotionTimer(BYTE byType, DWORD dwTimerId)
{
    if (m_aConfig[byType].bTimerRunning)
        return;
    m_aConfig[byType].bTimerRunning = 1;
    DWORD dwInterval = AUTO_POTION_DEFAULT_INTERVAL;
    if (m_bCustomInterval)
        dwInterval = GetInterval();
    g_pCGInterface->AddTimer(dwTimerId, dwInterval);
}

void CAutoPotion::StopPotionTimer(BYTE byType, DWORD dwTimerId)
{
    m_aConfig[byType].bTimerRunning = 0;
    g_pCGInterface->KillTimer(dwTimerId);
}

// 0x82D0E0: no HP potion while the player is a zombie (the timer keeps running).
void CAutoPotion::UpdateHealthPotion()
{
    if (!g_pLocalPlayer || !m_aConfig[AUTO_POTION_HEALTH].bEnabled)
        return;
    if ((g_pLocalPlayer->m_wActiveStates & STATE_BIT_ALIVE)
        && g_pLocalPlayer->m_dwUnknown450 /* the current HP */ <= m_aConfig[AUTO_POTION_HEALTH].dwThreshold)
    {
        if (!(g_pLocalPlayer->m_dwAbnormalMask & ABNORMAL_ZOMBIE))
            UseConfiguredPotion(AUTO_POTION_HEALTH);
        StartPotionTimer(AUTO_POTION_HEALTH, TIMER_AUTO_POTION_HEALTH);
    }
    else
    {
        StopPotionTimer(AUTO_POTION_HEALTH, TIMER_AUTO_POTION_HEALTH);
    }
}

// 0x82D160
void CAutoPotion::UpdateManaPotion()
{
    if (!g_pLocalPlayer || !m_aConfig[AUTO_POTION_MANA].bEnabled)
        return;
    if ((g_pLocalPlayer->m_wActiveStates & STATE_BIT_ALIVE)
        && g_pLocalPlayer->m_dwMana <= m_aConfig[AUTO_POTION_MANA].dwThreshold)
    {
        UseConfiguredPotion(AUTO_POTION_MANA);
        StartPotionTimer(AUTO_POTION_MANA, TIMER_AUTO_POTION_MANA);
    }
    else
    {
        StopPotionTimer(AUTO_POTION_MANA, TIMER_AUTO_POTION_MANA);
    }
}

// 0x82D1D0: no cure potion while stunned (the timer keeps running).
void CAutoPotion::UpdateCurePotion()
{
    if (!g_pLocalPlayer || !m_aConfig[AUTO_POTION_CURE].bEnabled)
        return;
    if ((g_pLocalPlayer->m_wActiveStates & STATE_BIT_ALIVE) && g_pLocalPlayer->m_dwAbnormalMask)
    {
        if (!(g_pLocalPlayer->m_dwAbnormalMask & ABNORMAL_STUN))
            UseConfiguredPotion(AUTO_POTION_CURE);
        StartPotionTimer(AUTO_POTION_CURE, TIMER_AUTO_POTION_CURE);
    }
    else
    {
        StopPotionTimer(AUTO_POTION_CURE, TIMER_AUTO_POTION_CURE);
    }
}

// 0x82CF60. One WORD per entry: bit 15 enabled, bits 8..14 percent, bits 4..7 the slot's tens
// digit + 1, bits 0..3 its units (10 for a multiple of ten). The byte: bit 7 custom interval,
// bits 0..6 the interval in 100 ms. Not in the original (fix): the slot is clamped to 51 like SetPotionSlotValue
// (the original clamped it to 40, so a potion on slot 41..51 fired slot 40 after the next login).
BYTE CAutoPotion::ApplyPackedSettings(WORD wHealth, WORD wMana, WORD wCure, BYTE byInterval)
{
    for (int i = 0; i < AUTO_POTION_COUNT; ++i)
    {
        WORD wPacked = 0;
        if (i == AUTO_POTION_HEALTH)
            wPacked = wHealth;
        else if (i == AUTO_POTION_MANA)
            wPacked = wMana;
        else if (i == AUTO_POTION_CURE)
            wPacked = wCure;

        SAutoPotionConfig& config = m_aConfig[i];
        config.byPercent = (BYTE)((wPacked & PACKED_PERCENT_MASK) >> 8);
        config.action.byMode = AUTO_POTION_ACTION_USE_SHORTCUT;
        BYTE byUnits = (BYTE)(wPacked & 0x0F);
        BYTE byTens  = (BYTE)((wPacked & 0xFF) >> 4);
        if (byTens || byUnits)
        {
            int nSlot = byUnits + 10 * (BYTE)(byTens - 1);
            if (nSlot >= AUTO_POTION_MAX_SLOT)
                nSlot = AUTO_POTION_MAX_SLOT;
            config.action.dwSlot = nSlot;
        }
        else
        {
            config.action.dwSlot = 0;
        }
        config.bEnabled = (wPacked & PACKED_ENABLED) ? 1 : 0;
    }
    m_dwInterval = 100 * (byInterval & PACKED_INTERVAL_MASK);
    m_bCustomInterval = byInterval >> 7;
    return m_bCustomInterval;
}

// 0x82D2E0
void CAutoPotion::SendSettings()
{
    if (!BeginNetRequest(OPCODE_AUTO_POTION_SETTINGS, FALSE))
        return;
    CMsgStreamBuffer msg(OPCODE_AUTO_POTION_SETTINGS);
    msg << AUTO_POTION_SETTINGS_KIND;
    for (int i = 0; i < AUTO_POTION_COUNT; ++i)
    {
        const SAutoPotionConfig& config = m_aConfig[i];
        WORD wPacked = (WORD)((config.byPercent << 8) & PACKED_PERCENT_MASK);
        BYTE byTens = 0;
        BYTE byUnits = 0;
        if (config.action.dwSlot)
        {
            byTens  = (BYTE)(config.action.dwSlot / 10);
            byUnits = (BYTE)(config.action.dwSlot % 10);
            if (byUnits)
                ++byTens;
            else
                byUnits = 10;
        }
        wPacked |= (WORD)((byUnits & 0x0F) | ((byTens & 0x0F) << 4));
        if (config.bEnabled)
            wPacked |= PACKED_ENABLED;
        msg << wPacked;
    }
    BYTE byInterval = (BYTE)(m_dwInterval / 100);
    if (m_bCustomInterval)
        byInterval |= PACKED_CUSTOM_INTERVAL;
    msg << byInterval;
    SendNetMessage(&msg);
}
