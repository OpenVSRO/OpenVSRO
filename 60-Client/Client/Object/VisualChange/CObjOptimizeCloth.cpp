#include "CObjOptimizeCloth.h"

#include "Condition_OptimizeCloth.h"   // the owned condition class (Condition_* batch)

typedef CharacterVisualChange::Condition   Condition;
typedef CharacterVisualChange::VisualData  VisualData;

// 0x4E9DC0
CharacterVisualChange::CObjOptimizeCloth::CObjOptimizeCloth()
{
}

// 0x4E9DE0 (vftable slot 5)
Condition* CharacterVisualChange::CObjOptimizeCloth::CreateCondition()
{
    return new CharacterVisualChange::Condition_OptimizeCloth;   // 0x4E83F0 ctor, m_value = 5 (null-guarded new)
}

// 0x4EA500 (vftable slot 6)
VisualData* CharacterVisualChange::CObjOptimizeCloth::CreateVisualData()
{
    return new VisualData;
}
