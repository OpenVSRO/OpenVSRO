#pragma once

#include "CharacterVisualChange.h"

// CharacterVisualChange::Condition_SkillCodeName (RTTI .?AUCondition_SkillCodeName@CharacterVisualChange@@,
// vftable 0x00D81B00, object extent 0x1C). Direct base Condition. Holds NO strings: LoadArguments
// resolves two wide code names into DWORD ids. Overrides MatchesCondition (2), LoadArguments (3),
// EvaluatePrimary (4) and EvaluateSecondary (5). Base of Condition_Skill.
struct CharacterVisualChange::Condition_SkillCodeName : public CharacterVisualChange::Condition
{
    // 0x4E8070: zero m_field08 and the four added fields; set m_value = 3 (Condition_Skill inherits it).
    Condition_SkillCodeName();

    // 0x4E85D0 (slot 2): base predicate AND this skill id equals the query's.
    virtual bool MatchesCondition(const Condition* pOther);
    // 0x4EB5D0 (slot 3): parse flag/visual-id ints and skill/resource code names; succeeds only if a
    // skill id resolved.
    virtual bool LoadArguments(const LVector<int>::Type* pInts,
                               const LVector<LWString>::Type* pTokens);
    // 0x4E92F0 (slot 4): apply the skill visual to pChar (set the visual id + its flag, apply resource).
    virtual int EvaluatePrimary(CICharactor* pChar);
    // 0x4E8E20 (slot 5): restore it (optional model refresh, clear the visual id, remove resource).
    virtual int EvaluateSecondary(CICharactor* pChar);

    DWORD m_dwFlag;         // +0x0C  1 when int[0] was non-zero (drives the model refresh in slot 5)
    DWORD m_dwVisualId;     // +0x10  the character visual id applied (int[1], when non-zero)
    DWORD m_dwSkillId;      // +0x14  resolved id of the skill code name (token[0]); required
    DWORD m_dwResourceId;   // +0x18  resolved id of the resource code name (token[1])

    // 0x4E8600 (static): remove a visual resource from pChar (no-op on a null char or resource id).
    static int RemoveVisualResource(CICharactor* pChar, int nResourceId);
    // 0x4E8E90 (static): apply a visual resource to pChar through the global effect manager.
    static int ApplyVisualResource(CICharactor* pChar, int nResourceId);
};

C_ASSERT(sizeof(CharacterVisualChange::Condition_SkillCodeName) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(CharacterVisualChange::Condition_SkillCodeName, m_dwFlag) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(CharacterVisualChange::Condition_SkillCodeName, m_dwVisualId) == (sizeof(void*) == 8 ? 20 : 0x10));
C_ASSERT(offsetof(CharacterVisualChange::Condition_SkillCodeName, m_dwSkillId) == (sizeof(void*) == 8 ? 24 : 0x14));
C_ASSERT(offsetof(CharacterVisualChange::Condition_SkillCodeName, m_dwResourceId) == (sizeof(void*) == 8 ? 28 : 0x18));
