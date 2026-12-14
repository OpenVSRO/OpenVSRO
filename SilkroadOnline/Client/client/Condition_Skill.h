#pragma once

#include "Condition_SkillCodeName.h"

// CharacterVisualChange::Condition_Skill (RTTI .?AUCondition_Skill@CharacterVisualChange@@, vftable
// 0x00D81BC4, object extent 0x1C). Direct base Condition_SkillCodeName; adds nothing and overrides
// nothing (its vftable copies Condition_SkillCodeName's slots). m_value = 3.
struct CharacterVisualChange::Condition_Skill : public CharacterVisualChange::Condition_SkillCodeName
{
    // 0x4E82E0: base ctors zero the fields and set m_value = 3; this re-sets m_value = 3 (binary does so).
    Condition_Skill();
};

C_ASSERT(sizeof(CharacterVisualChange::Condition_Skill) == (sizeof(void*) == 8 ? 32 : 0x1C));
