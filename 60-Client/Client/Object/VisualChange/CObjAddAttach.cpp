#include "CObjAddAttach.h"

#include "Condition_AddAttach.h"   // the owned condition class (Condition_* batch)

typedef CharacterVisualChange::Condition   Condition;
typedef CharacterVisualChange::VisualData  VisualData;

// 0x4E9C90
CharacterVisualChange::CObjAddAttach::CObjAddAttach()
{
}

// 0x4E9CB0 (vftable slot 5)
Condition* CharacterVisualChange::CObjAddAttach::CreateCondition()
{
    return new CharacterVisualChange::Condition_AddAttach;   // 0x4E8340 ctor, m_value = 4 (null-guarded new)
}

// 0x4EA420 (vftable slot 6)
VisualData* CharacterVisualChange::CObjAddAttach::CreateVisualData()
{
    return new VisualData;
}
