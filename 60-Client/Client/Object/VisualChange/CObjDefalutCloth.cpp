#include "CObjDefalutCloth.h"

#include "Condition_DefaultCloth.h"   // the owned condition class (Condition_* batch)

typedef CharacterVisualChange::Condition   Condition;
typedef CharacterVisualChange::VisualData  VisualData;

// 0x4E9B70
CharacterVisualChange::CObjDefalutCloth::CObjDefalutCloth()
{
}

// 0x4E9B90 (vftable slot 5)
Condition* CharacterVisualChange::CObjDefalutCloth::CreateCondition()
{
    return new CharacterVisualChange::Condition_DefaultCloth;   // 0x4E8290 ctor, m_value = 2 (null-guarded new)
}

// 0x4EA340 (vftable slot 6)
VisualData* CharacterVisualChange::CObjDefalutCloth::CreateVisualData()
{
    return new VisualData;
}
