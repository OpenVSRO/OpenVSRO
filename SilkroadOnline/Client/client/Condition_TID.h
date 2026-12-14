#pragma once

#include "CharacterVisualChange.h"

// CharacterVisualChange::Condition_TID (RTTI .?AUCondition_TID@CharacterVisualChange@@, vftable
// 0x00D81AC8, object extent 0x10). Direct base Condition. Matches on a packed type-id and overrides
// MatchesCondition (slot 2) and LoadArguments (slot 3). Base of Condition_Item / Condition_VisualSlot /
// Condition_DefaultCloth.
struct CharacterVisualChange::Condition_TID : public CharacterVisualChange::Condition
{
    // 0x4E7FD0: base ctor zeroes m_value / m_field08; this zeroes m_dwTypeId. m_value stays 0.
    Condition_TID();

    // 0x4E8570 (slot 2): base predicate AND this type-id equals the query's type-id.
    virtual bool MatchesCondition(const Condition* pOther);
    // 0x4EB540 (slot 3): read column int[0] into m_dwTypeId; needs at least one int argument.
    virtual bool LoadArguments(const LVector<int>::Type* pInts,
                               const LVector<LWString>::Type* pTokens);

    DWORD m_dwTypeId;   // +0x0C  packed type id this condition matches
};

C_ASSERT(sizeof(CharacterVisualChange::Condition_TID) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CharacterVisualChange::Condition_TID, m_dwTypeId) == (sizeof(void*) == 8 ? 16 : 0x0C));
