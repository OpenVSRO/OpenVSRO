#pragma once

#include "CharacterVisualChange.h"

// CharacterVisualChange::CObjDefalutCloth (RTTI .?AVCObjDefalutCloth@CharacterVisualChange@@, vftable
// 0xD81C9C, object extent 0x10; original misspelling "Defalut" preserved to match the RTTI name).
// Factory type id 6. Owns a Condition_DefaultCloth (its m_value is 2, same as Condition_Avartar).
// Overrides only the two abstract factory slots.
class CharacterVisualChange::CObjDefalutCloth : public CharacterVisualChange::CObject
{
public:
    CObjDefalutCloth();   // 0x4E9B70

    virtual Condition*  CreateCondition();    // slot 5, 0x4E9B90
    virtual VisualData* CreateVisualData();   // slot 6, 0x4EA340
};

C_ASSERT(sizeof(CharacterVisualChange::CObjDefalutCloth) == (sizeof(void*) == 8 ? 32 : 0x10));
