#pragma once

#include "CharacterVisualChange.h"

// CharacterVisualChange::CObjAddAttach (RTTI .?AVCObjAddAttach@CharacterVisualChange@@, vftable
// 0xD81CDC, object extent 0x10). Factory type id 4. Owns a Condition_AddAttach. Overrides only the
// two abstract factory slots.
class CharacterVisualChange::CObjAddAttach : public CharacterVisualChange::CObject
{
public:
    CObjAddAttach();   // 0x4E9C90

    virtual Condition*  CreateCondition();    // slot 5, 0x4E9CB0
    virtual VisualData* CreateVisualData();   // slot 6, 0x4EA420
};

C_ASSERT(sizeof(CharacterVisualChange::CObjAddAttach) == (sizeof(void*) == 8 ? 32 : 0x10));
