#pragma once

#include "CharacterVisualChange.h"

// CharacterVisualChange::CObjOptimizeCloth (RTTI .?AVCObjOptimizeCloth@CharacterVisualChange@@,
// vftable 0xD81D1C, object extent 0x10). Factory type id 5. Owns a Condition_OptimizeCloth. Overrides
// only the two abstract factory slots.
class CharacterVisualChange::CObjOptimizeCloth : public CharacterVisualChange::CObject
{
public:
    CObjOptimizeCloth();   // 0x4E9DC0

    virtual Condition*  CreateCondition();    // slot 5, 0x4E9DE0
    virtual VisualData* CreateVisualData();   // slot 6, 0x4EA500
};

C_ASSERT(sizeof(CharacterVisualChange::CObjOptimizeCloth) == (sizeof(void*) == 8 ? 32 : 0x10));
