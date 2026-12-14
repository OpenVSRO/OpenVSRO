#pragma once

#include "CharacterVisualChange.h"

// CharacterVisualChange::CObjAvartar (RTTI .?AVCObjAvartar@CharacterVisualChange@@, vftable 0xD81C7C,
// object extent 0x10). Factory type id 2. Owns a Condition_Avartar. Overrides the two factory slots
// plus BuildVisualOutput (2): the avatar visual is resolved by reverse-lookup of a visual key.
class CharacterVisualChange::CObjAvartar : public CharacterVisualChange::CObject
{
public:
    CObjAvartar();   // 0x4E9AE0

    virtual int         BuildVisualOutput(const CCObjCharacter* pChar, VisualOutput* pOut);  // slot 2, 0x4EAA60
    virtual Condition*  CreateCondition();                                            // slot 5, 0x4E9B00
    virtual VisualData* CreateVisualData();                                           // slot 6, 0x4EA2D0
};

C_ASSERT(sizeof(CharacterVisualChange::CObjAvartar) == (sizeof(void*) == 8 ? 32 : 0x10));
