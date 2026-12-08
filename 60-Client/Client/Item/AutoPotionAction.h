#pragma once

// AutoPotionAction.h: SAutoPotionAction, what an auto-potion entry does when it fires
// (SAutoPotionConfig::action). No RTTI; struct and member names ours (AutoPotion.cpp).

#include <windows.h>

// The one action the client knows: use the item of an under-menu-bar shortcut slot.
enum { AUTO_POTION_ACTION_USE_SHORTCUT = 2 };

// SAutoPotionAction (0x08)
struct SAutoPotionAction
{
    // 0x82D450
    SAutoPotionAction() : byMode(0), dwSlot(0) {}
    // 0x82D460 (only the dead CAutoPotion::ResetSettings 0x82D250 calls it)
    void Set(BYTE byNewMode, DWORD dwNewSlot) { byMode = byNewMode; dwSlot = dwNewSlot; }

    BYTE    byMode;         // +00 AUTO_POTION_ACTION_*, 0 = none
    BYTE    abyPad01[3];
    DWORD   dwSlot;         // +04 the shortcut slot (0..AUTO_POTION_MAX_SLOT)
};

C_ASSERT(FIELD_OFFSET(SAutoPotionAction, dwSlot) == 0x04);
C_ASSERT(sizeof(SAutoPotionAction) == 0x08);
