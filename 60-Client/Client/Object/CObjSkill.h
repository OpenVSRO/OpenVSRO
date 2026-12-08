#pragma once

#include "Client/Object/VisualChange/CharacterVisualChange.h"

// CharacterVisualChange::CObjSkill (RTTI .?AVCObjSkill@CharacterVisualChange@@, vftable 0xD81CBC,
// object extent 0x10). Factory type id 3. Owns a Condition_Skill. Overrides only the two abstract
// factory slots; the request/evaluator slots stay the inherited CObject bodies.
class CharacterVisualChange::CObjSkill : public CharacterVisualChange::CObject
{
public:
    CObjSkill();   // 0x4E9C00

    virtual Condition*  CreateCondition();    // slot 5, 0x4E9C20
    virtual VisualData* CreateVisualData();   // slot 6, 0x4EA3B0
};

C_ASSERT(sizeof(CharacterVisualChange::CObjSkill) == 0x10);
