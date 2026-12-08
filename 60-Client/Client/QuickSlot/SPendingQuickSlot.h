#pragma once

#include <windows.h>

// SPendingQuickSlot: one quick-bar entry of the server's list that arrived before the quick bar was
// bound (6 bytes, packed); CNIFUnderMenuBar::ApplyPendingQuickSlots (0x60B260) hands each to
// SetQuickSlotData and frees the list. No RTTI; name ours.
#pragma pack(push, 1)
struct SPendingQuickSlot
{
    BYTE  byIndex;      // +0 the quick-bar slot
    BYTE  bySubKind;    // +1 CIFSlotWithHelp::SLOT_KIND_*
    DWORD dwData;       // +2 the slot's target (skill / item slot / action)
};
#pragma pack(pop)
C_ASSERT(sizeof(SPendingQuickSlot) == 6);

// 0x00EF1B64: TRUE when the server's list carried no valid marker (the list is then dropped; defined in
// NetProcessInObject.cpp, CNetProcessIn::ReadPendingQuickSlots).
extern BOOL g_bPendingQuickSlotsDiscarded;
// 0x00EF1B68 / 0x00EF1B6C: the pending list (malloc'd) and its entry count (defined in
// CNIFUnderMenuBar.cpp; CICPlayer::OnDestroy frees it too).
extern SPendingQuickSlot* g_pPendingQuickSlots;
extern int                g_nPendingQuickSlotCount;
