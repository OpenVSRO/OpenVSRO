#include "CObjSkill.h"

#include "Client/Object/VisualChange/Condition_Skill.h"   // the owned condition class (Condition_* batch)

typedef CharacterVisualChange::Condition   Condition;
typedef CharacterVisualChange::VisualData  VisualData;

// 0x4E9C00
CharacterVisualChange::CObjSkill::CObjSkill()
{
}

// 0x4E9C20 (vftable slot 5)
Condition* CharacterVisualChange::CObjSkill::CreateCondition()
{
    return new CharacterVisualChange::Condition_Skill;   // 0x4E82E0 ctor, m_value = 3 (null-guarded new)
}

// 0x4EA3B0 (vftable slot 6)
VisualData* CharacterVisualChange::CObjSkill::CreateVisualData()
{
    return new VisualData;
}
