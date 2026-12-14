#pragma once

#include "CharacterVisualChange.h"

// CharacterVisualChange::Condition_ItemCodeName (RTTI
// .?AUCondition_ItemCodeName@CharacterVisualChange@@, vftable 0x00D81B1C, object extent 0x10). Direct
// base Condition. LoadArguments resolves one wide code name into a ref-object (item) id. Overrides
// MatchesCondition (2) and LoadArguments (3). Base of Condition_AddAttach / Condition_Time.
struct CharacterVisualChange::Condition_ItemCodeName : public CharacterVisualChange::Condition
{
    // 0x4E80D0: base ctor zeroes m_value / m_field08; this zeroes m_dwItemId. m_value stays 0.
    Condition_ItemCodeName();

    // 0x4E8630 (slot 2): base predicate AND this item id equals the query's.
    virtual bool MatchesCondition(const Condition* pOther);
    // 0x4EB700 (slot 3): resolve token[0] to a ref-object id via the global data manager; needs 2 tokens.
    virtual bool LoadArguments(const LVector<int>::Type* pInts,
                               const LVector<LWString>::Type* pTokens);

    DWORD m_dwItemId;   // +0x0C  resolved ref-object (item) id
};

C_ASSERT(sizeof(CharacterVisualChange::Condition_ItemCodeName) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CharacterVisualChange::Condition_ItemCodeName, m_dwItemId) == (sizeof(void*) == 8 ? 16 : 0x0C));
