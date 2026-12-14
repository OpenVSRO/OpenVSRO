#pragma once

#include "Condition_ItemCodeName.h"

// CharacterVisualChange::Condition_Time (RTTI .?AUCondition_Time@CharacterVisualChange@@, vftable
// 0x00D81B38, object extent 0x20). Direct base Condition_ItemCodeName. Holds a game-time hour window
// (start/end, 24-hour) plus two resource ids. Overrides MatchesCondition (2), LoadArguments (3),
// EvaluatePrimary (4) and EvaluateSecondary (5), and adds the non-virtual MatchesTimeRange /
// OverlapsHours helpers. Base of Condition_GameTime.
struct CharacterVisualChange::Condition_Time : public CharacterVisualChange::Condition_ItemCodeName
{
    // 0x4E8120: base ctors zero m_value / m_field08 / m_dwItemId; this zeroes the five added fields.
    Condition_Time();

    // 0x4E8EE0 (slot 2): Condition_ItemCodeName predicate AND the query's hour window overlaps ours.
    virtual bool MatchesCondition(const Condition* pOther);
    // 0x4EB810 (slot 3): Condition_ItemCodeName::LoadArguments, then parse the two resource code names
    // (token[1]/token[2]) and the packed start/end hours from int[0]; needs 2 ints and 4 tokens.
    virtual bool LoadArguments(const LVector<int>::Type* pInts,
                               const LVector<LWString>::Type* pTokens);
    // 0x4E9340 (slot 4): apply both resource A and resource B to pChar.
    virtual int EvaluatePrimary(CICharactor* pChar);
    // 0x4E9380 (slot 5): remove resource A, then APPLY resource B (asymmetric — preserved quirk).
    virtual int EvaluateSecondary(CICharactor* pChar);

    // 0x4E8F10 (non-virtual): tag-match the game-time condition, then test the hour-window overlap.
    // Uses MatchesTag (m_value only), so the item id is ignored. Called by CObjTime::RejectRequest.
    int MatchesTimeRange(const Condition* pGameTime);

    DWORD m_dwLastInRange;  // +0x10  zeroed by the ctor; CObjTime::RejectRequest's last MatchesTimeRange
                            //        result (a transition re-applies the visual)
    WORD  m_wStartHour;     // +0x14  window start hour (0..24), high byte of int[0]
    WORD  m_wEndHour;       // +0x16  window end hour   (0..24), low  byte of int[0]
    DWORD m_dwResourceIdA;  // +0x18  resolved id of resource code name token[1]
    DWORD m_dwResourceIdB;  // +0x1C  resolved id of resource code name token[2]

    // 0x4E86F0 (static): remove a visual resource from pChar (no-op on a null char or resource id).
    static int RemoveVisualResource(CICharactor* pChar, int nResourceId);
    // 0x4E8F40 (static): apply a visual resource to pChar through the global effect manager.
    static int ApplyVisualResource(CICharactor* pChar, int nResourceId);

private:
    // 0x4E8660 helper: build 24-bit hour masks for this window and the query window; true when they
    // overlap. Reads this->m_wStartHour / m_wEndHour; the arguments are the query window's hours.
    bool OverlapsHours(WORD wQueryStart, WORD wQueryEnd) const;
    // Build the 24-bit mask of hours covered by [wFrom, wTo] (wrapping when wFrom > wTo).
    static unsigned int HourMask(WORD wFrom, WORD wTo);
};

C_ASSERT(sizeof(CharacterVisualChange::Condition_Time) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(CharacterVisualChange::Condition_Time, m_wStartHour) == (sizeof(void*) == 8 ? 28 : 0x14));
C_ASSERT(offsetof(CharacterVisualChange::Condition_Time, m_wEndHour) == (sizeof(void*) == 8 ? 30 : 0x16));
C_ASSERT(offsetof(CharacterVisualChange::Condition_Time, m_dwResourceIdA) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(offsetof(CharacterVisualChange::Condition_Time, m_dwResourceIdB) == (sizeof(void*) == 8 ? 36 : 0x1C));
