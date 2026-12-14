#pragma once

#include "Condition_TID.h"

// CharacterVisualChange::Condition_VisualSlot (RTTI .?AUCondition_VisualSlot@CharacterVisualChange@@,
// vftable 0x00D81AE4, object extent 0x14). Direct base Condition_TID. Adds a visual-slot id and
// overrides MatchesCondition (slot 2) and LoadArguments (slot 3). Base of Condition_Avartar.
struct CharacterVisualChange::Condition_VisualSlot : public CharacterVisualChange::Condition_TID
{
    // 0x4E8020: base ctors zero m_value / m_field08 / m_dwTypeId; this zeroes m_dwVisualSlot.
    Condition_VisualSlot();

    // 0x4E85A0 (slot 2): Condition_TID predicate AND this visual slot equals the query's.
    virtual bool MatchesCondition(const Condition* pOther);
    // 0x4EB580 (slot 3): Condition_TID::LoadArguments, then read int[1] into m_dwVisualSlot (needs 2 ints).
    virtual bool LoadArguments(const LVector<int>::Type* pInts,
                               const LVector<LWString>::Type* pTokens);

    DWORD m_dwVisualSlot;   // +0x10  avatar visual slot id
};

C_ASSERT(sizeof(CharacterVisualChange::Condition_VisualSlot) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(CharacterVisualChange::Condition_VisualSlot, m_dwVisualSlot) == (sizeof(void*) == 8 ? 24 : 0x10));
