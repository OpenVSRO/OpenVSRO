#pragma once

#include "CharacterVisualChange.h"

// CharacterVisualChange::Condition_Material (RTTI .?AUCondition_Material@CharacterVisualChange@@, vftable
// 0x00D81B54, object extent 0x10). Direct base Condition. Matches on a material id and overrides
// MatchesCondition (slot 2) and LoadArguments (slot 3). Base of Condition_OptimizeCloth.
struct CharacterVisualChange::Condition_Material : public CharacterVisualChange::Condition
{
    // 0x4E81A0: base ctor zeroes m_value / m_field08; this zeroes m_dwMaterial. m_value stays 0.
    Condition_Material();

    // 0x4E8720 (slot 2): base predicate AND this material id equals the query's.
    virtual bool MatchesCondition(const Condition* pOther);
    // 0x4EB940 (slot 3): read column int[0] into m_dwMaterial; needs 2 ints but reads only int[0].
    virtual bool LoadArguments(const LVector<int>::Type* pInts,
                               const LVector<LWString>::Type* pTokens);

    DWORD m_dwMaterial;   // +0x0C  material id this condition matches
};

C_ASSERT(sizeof(CharacterVisualChange::Condition_Material) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CharacterVisualChange::Condition_Material, m_dwMaterial) == (sizeof(void*) == 8 ? 16 : 0x0C));
